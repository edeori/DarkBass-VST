#pragma once

#include "EngineSupport.h"

namespace bassmvrk::distortion
{
    // DARKMATTER: wet-only engine inspired by the B7K clone analysis. Based on the Black Mirror VII clone
    // reference, not a verified Ultra trace. The optional pedal voicing is an
    // empirical DI/DG calibration, not a claim about physical component values.
    // See docs/IMPERIUM-CALIBRATION.md.
    class DarkmatterEngine
    {
    public:
        // Ideal unity-gain Sallen-Key section, bilinear transform without
        // prewarp. Cground is the capacitor from the buffer input to ground.
        class SallenKey
        {
        public:
            void prepare (double fs, double r1, double r2, double cGround, double cFeedback) noexcept
            {
                const auto k = 2.0 * fs;
                const auto p = cGround * (r1 + r2) * k;
                const auto q = r1 * r2 * cGround * cFeedback * k * k;
                b0 = 1.0 / (1.0 + p + q);
                a1 = 2.0 * (1.0 - q) * b0;
                a2 = (1.0 - p + q) * b0;
                reset();
            }
            double process (double x) noexcept
            {
                const auto y = b0 * x + z1;
                z1 = 2.0 * b0 * x - a1 * y + z2;
                z2 = b0 * x - a2 * y;
                return y;
            }
            void reset() noexcept { z1 = z2 = 0.0; }
        private:
            double b0 = 1.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;
        };

        // Own CMOS open-loop approximation y=-V*tanh(A*v/V), closed around
        // the 6k8 input / 330k feedback resistors. Not a CD4049 transistor
        // macromodel. Bias, supply droop and transistor mismatch are omitted.
        static constexpr double cmosRail = 4.5;
        static constexpr double cmosOpenLoopGain = 1000.0;
        static constexpr double feedbackRatio = 6800.0 / 330000.0;

        // Analog (b2, b1, b0, a2, a1, a0) of the post-clip bridged-T + first
        // Sallen-Key network, factored offline (see prepare()).
        static constexpr double notchSection[6]   { 4.9368e-08, 9.0440e-05, 1.0, 1.36055802e-07, 2.42981149e-03, 1.0 };
        static constexpr double lowpassSection[6] { 0.0, 0.0, 1.0, 7.98272463e-11, 2.56285112e-05, 1.0 };

        static double cmosInverter (double input) noexcept
        {
            if (! std::isfinite (input) || std::abs (input) < 1e-30)
                return 0.0;
            constexpr auto r = feedbackRatio;
            constexpr auto a = cmosOpenLoopGain;
            auto low = -cmosRail, high = cmosRail;
            auto y = std::clamp (-a * input / (1.0 + r + a * r), low, high);
            // Monotone residual, safeguarded Newton. Bounded work and no LUT.
            for (int i = 0; i < 24; ++i)
            {
                const auto t = std::tanh (a * (input + r * y) / ((1.0 + r) * cmosRail));
                const auto residual = y + cmosRail * t;
                if (std::abs (residual) < 1e-12)
                    break;
                if (residual > 0.0) high = y; else low = y;
                const auto candidate = y - residual / (1.0 + a * r / (1.0 + r) * (1.0 - t * t));
                y = candidate > low && candidate < high ? candidate : 0.5 * (low + high);
            }
            return y;
        }

        void prepare (double processingSampleRate) noexcept
        {
            rate = std::max (8000.0, processingSampleRate);
            drive.prepare (rate); character.prepare (rate);
            inputHP.setAnalogTimeConstant (rate, 1e6 * 100e-9);
            // C2 1n into R4 100k + R5 1M (gate to ground): the drive path
            // only sees ~145 Hz and up; the clean blend carries the lows.
            jfetCouplingHP.setAnalogTimeConstant (rate, 1e-9 * (100e3 + 1e6));
            attackHP.setCutoff (rate, 1800.0);
            driveFeedback.setAnalogTimeConstant (rate, 330000.0 * 47e-12);
            recoveryHP.setAnalogTimeConstant (rate, 1010000.0 * 2.2e-6);
            // Bridged-T (R22 100k, C16 680p, R23 33k, C17 22n) loaded by the
            // first Sallen-Key (R24 10k, R25 22k, C18 1n, C27 1n), solved
            // exactly as one 4th-order network (Tools/Analysis/b7k_clone_mna.py)
            // and factored into two sections. Zeros: 716 Hz notch (Q 2.46);
            // poles: 67 Hz, 2.78 kHz | 7.23 kHz, 43.9 kHz.
            bridgedTNotch.prepare (rate, notchSection[0], notchSection[1], notchSection[2],
                                   notchSection[3], notchSection[4], notchSection[5]);
            bridgedTLowpass.prepare (rate, lowpassSection[0], lowpassSection[1], lowpassSection[2],
                                     lowpassSection[3], lowpassSection[4], lowpassSection[5]);
            configureOutputVoicing();
            reset();
        }

        void setParameters (double drive01, double character01, bool usePedalVoicing = false) noexcept
        {
            drive.setTarget (drive01); character.setTarget (character01);
            if (pedalVoicing != usePedalVoicing)
            {
                pedalVoicing = usePedalVoicing;
                configureOutputVoicing();
            }
        }

        void reset() noexcept
        {
            for (auto* f : { &inputHP, &jfetCouplingHP, &attackHP, &driveFeedback, &gruntHP,
                             &cmosBandwidth, &recoveryHP }) f->reset();
            bridgedTNotch.reset(); bridgedTLowpass.reset(); post2.reset();
            drive.reset(); character.reset();
        }

        float processSample (float input) noexcept
        {
            if (! std::isfinite (input)) { reset(); return 0.0f; }
            const auto d = drive.next();
            const auto c = character.next();
            // Reverse-log rheostat approximation, 100k -> 0, plus 3k3 + 1k.
            const auto pot = 100000.0 * (1.0 - (std::pow (20.0, d) - 1.0) / 19.0);
            const auto gain = 330000.0 / (4300.0 + pot);
            const auto x = 0.909 * jfetCouplingHP.highpass (inputHP.highpass (input));
            // Own bounded inverting JFET surrogate, NOT a traced J201 model.
            // The 0.1 scale stands in for the front voicing network's loss
            // (about -15..-24 dB in the clone) - provisional calibration.
            const auto front = -0.1 * x / std::sqrt (1.0 + 4.0 * x * x);
            const auto emphasis = front + 2.0 * c * attackHP.highpass (front);
            // BASSMVRK extension: leave the lower half unchanged and add up
            // to 24 dB into the rail/CMOS stages in the upper half. This is a
            // musical gain-range extension, not a claim about the B7K circuit.
            // Pedal mode omits the SECOND +24 dB boost, which overdrives
            // the imported engine excessively at the recorded 43.81 setting.
            const auto extraDrive = std::pow (10.0, 1.2 * std::max (0.0, 2.0 * d - 1.0));
            const auto driven = softRail ((pedalVoicing ? 1.0 : preampDriveBoost (d)) * extraDrive * (emphasis + driveFeedback.lowpass (gain * emphasis)), 4.0, 0.25);
            // Continuous fat -> tight coupling macro (not the pedal switch).
            const auto cap = 224.7e-9 * std::pow (4.7 / 224.7, c);
            gruntHP.setAnalogTimeConstant (rate, 6800.0 * cap);
            const auto clipped = cmosInverter (gruntHP.highpass (driven));
            const auto recovered = recoveryHP.highpass (cmosBandwidth.lowpass (clipped)) / cmosRail;
            const auto voiced = bridgedTLowpass.process (bridgedTNotch.process (recovered));
            // BASSMVRK upper-drive voicing: restore clipped mids removed by
            // the deep bridged-T scoop. Keep CMOS bandwidth and the final
            // low-pass on both paths; the lower Drive half is unchanged.
            // Pedal mode retains the scoop: bypassing it produced excess mids.
            return (float) post2.process (voiced + (pedalVoicing ? 0.0 : 0.65) * driveBite (d) * (recovered - voiced));
        }

    private:
        void configureOutputVoicing() noexcept
        {
            // Empirical wider bandwidth for the real DI/DG pair. These are
            // effective model time constants, not inferred pedal components.
            cmosBandwidth.setAnalogTimeConstant(rate, 330000.0 * (pedalVoicing ? 47e-12 : 220e-12));
            post2.prepare(rate, 22000.0, 47000.0, pedalVoicing ? 0.5e-9 : 1e-9, pedalVoicing ? 1.1e-9 : 2.2e-9);
        }
        bool pedalVoicing = false;
        double rate = 48000.0;
        Ramp drive, character;
        OnePole inputHP, jfetCouplingHP, attackHP, driveFeedback, gruntHP, cmosBandwidth, recoveryHP;
        AnalogBiquad bridgedTNotch, bridgedTLowpass;
        SallenKey post2;
    };
}
