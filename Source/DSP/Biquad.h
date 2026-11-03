#pragma once

#include <juce_core/juce_core.h>
#include <cmath>
#include <complex>
#include <vector>

namespace bassmvrk
{
    // RBJ-cookbook biquad, transposed direct form II, double-precision state.
    // Unlike juce::dsp::IIR::Coefficients, retuning never allocates, so it is
    // safe to call the set* functions from the audio thread.
    class Biquad
    {
    public:
        void prepare (int numChannels)
        {
            state.assign ((size_t) numChannels, {});
        }

        void reset()
        {
            for (auto& s : state)
                s = {};
        }

        void setBypass() noexcept
        {
            b0 = 1.0; b1 = b2 = a1 = a2 = 0.0;
        }

        // First-order shelf: geometric mean of pole/zero frequencies is hz.
        // Used by the measured wet-path Attack/Grunt response approximation.
        void setFirstOrderShelf(double sampleRate, double hz, double gainDb, bool high) noexcept
        {
            const auto gain = std::pow(10.0, gainDb / 20.0);
            const auto root = std::sqrt(gain);
            const auto w = std::tan(juce::MathConstants<double>::pi
                * juce::jlimit(1.0, sampleRate * 0.49, hz) / sampleRate);
            const auto zero = high ? w / root : w * root;
            const auto pole = high ? w * root : w / root;
            const auto scale = high ? gain : 1.0;
            setNormalised(scale * (1.0 + zero), scale * (zero - 1.0), 0.0,
                          1.0 + pole, pole - 1.0, 0.0);
        }

        void setLowpass (double sampleRate, double hz, double q) noexcept
        {
            const auto [cosW, alpha] = prewarp (sampleRate, hz, q);
            setNormalised ((1.0 - cosW) * 0.5, 1.0 - cosW, (1.0 - cosW) * 0.5,
                           1.0 + alpha, -2.0 * cosW, 1.0 - alpha);
        }

        void setHighpass (double sampleRate, double hz, double q) noexcept
        {
            const auto [cosW, alpha] = prewarp (sampleRate, hz, q);
            setNormalised ((1.0 + cosW) * 0.5, -(1.0 + cosW), (1.0 + cosW) * 0.5,
                           1.0 + alpha, -2.0 * cosW, 1.0 - alpha);
        }

        // RBJ bandpass, constant 0 dB peak for Q-independent audition level.
        void setBandpass (double sampleRate, double hz, double q) noexcept
        {
            const auto [cosW, alpha] = prewarp (sampleRate, hz, q);
            setNormalised (alpha, 0.0, -alpha, 1.0 + alpha, -2.0 * cosW, 1.0 - alpha);
        }

        void setPeak (double sampleRate, double hz, double q, double gainDb) noexcept
        {
            const auto [cosW, alpha] = prewarp (sampleRate, hz, q);
            const auto a = std::pow (10.0, gainDb / 40.0);
            setNormalised (1.0 + alpha * a, -2.0 * cosW, 1.0 - alpha * a,
                           1.0 + alpha / a, -2.0 * cosW, 1.0 - alpha / a);
        }

        // RBJ shelves with shelf slope S = 1 (no overshoot).
        void setLowShelf (double sampleRate, double hz, double gainDb) noexcept
        {
            const auto [cosW, alpha] = shelfTerms (sampleRate, hz, gainDb);
            const auto a = std::pow (10.0, gainDb / 40.0), sq = 2.0 * std::sqrt (a) * alpha;
            setNormalised (a * ((a + 1.0) - (a - 1.0) * cosW + sq), 2.0 * a * ((a - 1.0) - (a + 1.0) * cosW),
                           a * ((a + 1.0) - (a - 1.0) * cosW - sq),
                           (a + 1.0) + (a - 1.0) * cosW + sq, -2.0 * ((a - 1.0) + (a + 1.0) * cosW),
                           (a + 1.0) + (a - 1.0) * cosW - sq);
        }

        void setHighShelf (double sampleRate, double hz, double gainDb) noexcept
        {
            const auto [cosW, alpha] = shelfTerms (sampleRate, hz, gainDb);
            const auto a = std::pow (10.0, gainDb / 40.0), sq = 2.0 * std::sqrt (a) * alpha;
            setNormalised (a * ((a + 1.0) + (a - 1.0) * cosW + sq), -2.0 * a * ((a - 1.0) + (a + 1.0) * cosW),
                           a * ((a + 1.0) + (a - 1.0) * cosW - sq),
                           (a + 1.0) - (a - 1.0) * cosW + sq, 2.0 * ((a - 1.0) - (a + 1.0) * cosW),
                           (a + 1.0) - (a - 1.0) * cosW - sq);
        }

        // Magnitude response (dB) of the current coefficients, for displays.
        double magnitudeDb (double sampleRate, double hz) const noexcept
        {
            const auto w = juce::MathConstants<double>::twoPi * hz / sampleRate;
            const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
            const auto h = (b0 + b1 * z1 + b2 * z2) / (1.0 + a1 * z1 + a2 * z2);
            return 20.0 * std::log10 (std::abs (h) + 1.0e-12);
        }

        float processSample (int channel, float x) noexcept
        {
            auto& s = state[(size_t) channel];
            const auto in = (double) x;
            const auto y = b0 * in + s.z1;
            s.z1 = b1 * in - a1 * y + s.z2;
            s.z2 = b2 * in - a2 * y;
            return (float) y;
        }

    private:
        struct State { double z1 = 0.0, z2 = 0.0; };

        static std::pair<double, double> prewarp (double sampleRate, double hz, double q) noexcept
        {
            const auto w = juce::MathConstants<double>::twoPi
                         * juce::jlimit (1.0, sampleRate * 0.49, hz) / sampleRate;
            return { std::cos (w), std::sin (w) / (2.0 * q) };
        }

        // alpha = sin(w)/2 * sqrt((A + 1/A)(1/S - 1) + 2), which is
        // sin(w)/2 * sqrt(2) for S = 1 (independent of the gain).
        static std::pair<double, double> shelfTerms (double sampleRate, double hz, double) noexcept
        {
            const auto w = juce::MathConstants<double>::twoPi
                         * juce::jlimit (1.0, sampleRate * 0.49, hz) / sampleRate;
            return { std::cos (w), std::sin (w) * 0.5 * juce::MathConstants<double>::sqrt2 };
        }

        void setNormalised (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
        {
            b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0;
            a1 = na1 / na0; a2 = na2 / na0;
        }

        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        std::vector<State> state;
    };
}
