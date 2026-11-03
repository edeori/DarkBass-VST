#pragma once

#include <algorithm>
#include <cmath>

namespace bassmvrk::distortion
{
    constexpr double pi = 3.14159265358979323846;

    inline double unit (double x) noexcept
    {
        return std::isfinite (x) ? std::clamp (x, 0.0, 1.0) : 0.0;
    }

    // Common BASSMVRK extension, applied before each model's main clipper.
    // Unity in the lower half; smoothstep in dB reaches +24 dB at maximum.
    // Call with the sample-smoothed Drive so automation stays continuous.
    inline double preampDriveBoost (double drive01) noexcept
    {
        const auto t = std::max (0.0, 2.0 * unit (drive01) - 1.0);
        return std::pow (10.0, 1.2 * t * t * (3.0 - 2.0 * t));
    }

    // Upper-half post-clip voicing. More pre-clip gain cannot recover
    // harmonics removed by output filters. Input is sample-smoothed Drive.
    inline double driveBite (double drive01) noexcept
    {
        const auto t = std::max (0.0, 2.0 * unit (drive01) - 1.0);
        return t * t * (3.0 - 2.0 * t);
    }

    // Fixed storage, mono, bilinear one-pole. The integrator state is kept
    // when retuning. prepare/reset belong to the owning engine.
    class OnePole
    {
    public:
        void setAnalogTimeConstant (double sampleRate, double seconds) noexcept
        {
            bypass = seconds <= 0.0;
            k = 1.0 / (1.0 + 2.0 * sampleRate * seconds);
        }

        void setCutoff (double sampleRate, double hz) noexcept
        {
            const auto g = std::tan (pi * std::clamp (hz / sampleRate, 0.000001, 0.45));
            k = g / (1.0 + g);
            bypass = false;
        }

        double lowpass (double x) noexcept
        {
            if (bypass)
            {
                z = x;
                return x;
            }
            const auto v = (x - z) * k;
            const auto y = z + v;
            z = y + v;
            return y;
        }

        double highpass (double x) noexcept { return x - lowpass (x); }
        void reset() noexcept { z = 0.0; }

    private:
        double k = 1.0, z = 0.0;
        bool bypass = true;
    };

    // Analog biquad (b2 s^2 + b1 s + b0) / (a2 s^2 + a1 s + a0), discretised
    // with the bilinear transform (no prewarp; engines run oversampled).
    // Transposed direct form II, double precision.
    class AnalogBiquad
    {
    public:
        void prepare (double sampleRate, double b2, double b1, double b0, double a2, double a1, double a0) noexcept
        {
            const auto k = 2.0 * sampleRate, k2 = k * k;
            const auto n0 = b2 * k2 + b1 * k + b0, n1 = 2.0 * (b0 - b2 * k2), n2 = b2 * k2 - b1 * k + b0;
            const auto d0 = a2 * k2 + a1 * k + a0, d1 = 2.0 * (a0 - a2 * k2), d2 = a2 * k2 - a1 * k + a0;
            c0 = n0 / d0; c1 = n1 / d0; c2 = n2 / d0; e1 = d1 / d0; e2 = d2 / d0;
            reset();
        }
        double process (double x) noexcept
        {
            const auto y = c0 * x + z1;
            z1 = c1 * x - e1 * y + z2;
            z2 = c2 * x - e2 * y;
            return y;
        }
        void reset() noexcept { z1 = z2 = 0.0; }

    private:
        double c0 = 1.0, c1 = 0.0, c2 = 0.0, e1 = 0.0, e2 = 0.0, z1 = 0.0, z2 = 0.0;
    };

    // Sample-clocked ramp: repeated setTarget calls must not restart it.
    class Ramp
    {
    public:
        void prepare (double rate) noexcept { length = std::max (1, (int) (rate * 0.03)); reset(); }
        void setTarget (double value) noexcept
        {
            value = unit (value);
            if (std::abs (value - target) < 1.0e-12)   // same setting: keep ramping
                return;
            target = value;
            remaining = length;
            step = (target - current) / length;
        }
        void reset() noexcept { current = target; remaining = 0; step = 0.0; }
        double next() noexcept
        {
            if (remaining > 0)
            {
                current += step;
                if (--remaining == 0)
                    current = target;
            }
            return current;
        }
        double value() const noexcept { return current; }

    private:
        double current = 0.0, target = 0.0, step = 0.0;
        int remaining = 0, length = 1;
    };

    // Own analytic rail curve: linear centre, quadratic knee, constant rails.
    inline double softRail (double x, double rail = 3.0, double knee = 0.25) noexcept
    {
        const auto a = std::abs (x);
        if (a <= rail - knee)
            return x;
        if (a >= rail + knee)
            return std::copysign (rail, x);
        const auto over = a - (rail - knee);
        return std::copysign (a - over * over / (4.0 * knee), x);
    }

    // Solve x = v + 2 R Is sinh(v / nVt) for an antiparallel diode pair.
    // Initial estimate is an upper bound; Newton descends monotonically for
    // positive x. Input is bounded by the upstream rail/guard. No source LUT.
    inline double diodePair (double x, double resistance, double saturationCurrent,
                             double thermalVoltage) noexcept
    {
        const auto a = std::min (std::abs (x), 8.0);
        const auto scale = 2.0 * resistance * saturationCurrent;
        auto v = std::min (a, thermalVoltage * std::asinh (a / scale));
        for (int i = 0; i < 8; ++i)
        {
            const auto t = v / thermalVoltage;
            const auto residual = v + scale * std::sinh (t) - a;
            v -= residual / (1.0 + scale / thermalVoltage * std::cosh (t));
        }
        return std::copysign (v, x);
    }
}
