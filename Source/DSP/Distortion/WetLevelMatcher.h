#pragma once
#include <algorithm>
#include <cmath>

namespace bassmvrk::distortion
{
// Stereo-linked, bidirectional wet/dry power matching. The reference is
// the compressed pre-distortion signal, so compressor dynamics and the final
// manual Level control remain independent. One state per model, before blend.
class WetLevelMatcher
{
public:
    void prepare (double rate, bool fastTransients = false) noexcept
    {
        // HIGH-band fuzz can already saturate on a quiet high-frequency
        // tail. A 50 ms memory then suppresses the next pick attack. Track
        // that case over 1 ms; retain the slower window for bass cycles.
        powerCoeff = std::exp (-1.0 / ((fastTransients ? 0.001 : 0.05) * rate));
        // Power estimates already smooth the correction. A slow extra rise
        // biases compressed/transient-rich engines quieter than linear ones.
        // The fast power window already smooths HIGH-band gain. Another
        // asymmetric gain follower biases transient-rich fuzz quieter.
        releaseCoeff = fastTransients ? 0.0 : std::exp (-1.0 / (0.005 * rate));
        reset();
    }
    void reset() noexcept { dryPower = wetPower = 0.0; gain = 1.0; }
    float process (double dryMeanSquare, double wetMeanSquare) noexcept
    {
        dryPower = powerCoeff * dryPower + (1.0 - powerCoeff) * dryMeanSquare;
        wetPower = powerCoeff * wetPower + (1.0 - powerCoeff) * wetMeanSquare;
        // Match quiet engines too, with at most +24 dB correction. Below
        // -80 dBFS reference power (or effectively no wet signal), never
        // amplify noise/tails. Attenuation is still allowed in that region.
        constexpr double maxBoost = 15.848931924611133; // +24 dB
        const auto ceiling = dryPower >= 1e-8 && wetPower >= 1e-14 ? maxBoost : 1.0;
        const auto target = std::min (ceiling, std::sqrt (std::max (dryPower, 1e-20)
                                                        / std::max (wetPower, 1e-20)));
        gain = target < gain ? target : target + releaseCoeff * (gain - target);
        return (float) gain;
    }
private:
    double dryPower = 0.0, wetPower = 0.0, gain = 1.0;
    double powerCoeff = 0.0, releaseCoeff = 0.0;
};
}
