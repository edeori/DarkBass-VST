#pragma once
#include "Biquad.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Relative wet-output responses of captures 18–21 versus 17. This is an
// empirical low-level voicing model, not a pre-clipping circuit reconstruction.
// Since 0.1.3 it feeds the nonlinear engine, so switches also shape saturation.
// Flat/Flat adds no filtering. See docs/PEDAL-SWITCH-CALIBRATION.md.
class PedalVoicing
{
public:
    void setParameters(int attack, int grunt)
    {
        const auto a = juce::jlimit(0, 2, attack), g = juce::jlimit(0, 2, grunt);
        constexpr float attackHz[]{1885,1885,1298}, attackDb[]{-1.081f,0,8.146f};
        constexpr float attackOffset[]{-1.522f,0,4.266f};
        constexpr float gruntHz[]{2346,2346,518}, gruntDb[]{-9.854f,0,9.537f};
        constexpr float gruntOffset[]{-1.420f,0,0.500f};
        values[0].setTargetValue(attackHz[a]); values[1].setTargetValue(attackDb[a]);
        values[2].setTargetValue(gruntHz[g]); values[3].setTargetValue(gruntDb[g]);
        values[4].setTargetValue(attackOffset[a] + gruntOffset[g]);
    }
    void prepare(double sampleRate, int channels)
    {
        rate = sampleRate;
        for(auto& filter : filters) filter.prepare(channels);
        for(auto& value : values) value.reset(rate, 0.03);
        reset();
    }
    void reset()
    {
        for(auto& filter : filters) filter.reset();
        for(auto& value : values) value.setCurrentAndTargetValue(value.getTargetValue());
        phase = 0; retune();
    }
    void advance()
    {
        for(auto& value : values) value.getNextValue();
        if(phase++ == 0) retune();
        phase %= 16;
    }
    float processSample(int channel, float x)
    {
        return filters[1].processSample(channel, filters[0].processSample(channel, x)) * gain;
    }
    double magnitudeDb(double hz) const
    {
        return filters[0].magnitudeDb(rate,hz) + filters[1].magnitudeDb(rate,hz)
            + juce::Decibels::gainToDecibels(gain);
    }
private:
    void retune()
    {
        // Exact bypass coefficients also prevent a hidden pole state at Flat.
        if(std::abs(values[1].getCurrentValue()) < 1e-9f) filters[0].setBypass();
        else filters[0].setFirstOrderShelf(rate,values[0].getCurrentValue(),values[1].getCurrentValue(),true);
        if(std::abs(values[3].getCurrentValue()) < 1e-9f) filters[1].setBypass();
        else filters[1].setFirstOrderShelf(rate,values[2].getCurrentValue(),values[3].getCurrentValue(),false);
        gain = juce::Decibels::decibelsToGain(values[4].getCurrentValue());
    }
    double rate = 48000;
    int phase = 0;
    float gain = 1;
    std::array<bassmvrk::Biquad,2> filters;
    std::array<juce::SmoothedValue<float>,5> values;
};
