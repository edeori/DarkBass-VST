#pragma once
#include "Biquad.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Relative small-signal EQ fit to the 2026-11-03 pedal captures.
// Nominal switch labels are retained; measured centres differ. Gain remains dB,
// not a calibrated physical pot law. See docs/PEDAL-EQ-CALIBRATION.md.
// Allocation-free retuning, smoothed gains and mid frequencies.
class ToneStack
{
public:
    void setParameters(float bass, float lowMid, float highMid, float treble, int lowChoice, int highChoice)
    {
        const float values[]{bass, lowMid, highMid, treble};
        for (size_t i=0; i<4; ++i) gains[i].setTargetValue(values[i]);
        constexpr float low[]{376,551,1106}, high[]{705,1506,3111};
        constexpr float lowQ[]{0.436f,0.432f,0.460f}, highQ[]{0.492f,0.428f,0.441f};
        lowFrequency.setTargetValue(low[juce::jlimit(0,2,lowChoice)]);
        highFrequency.setTargetValue(high[juce::jlimit(0,2,highChoice)]);
        lowWidth.setTargetValue(lowQ[juce::jlimit(0,2,lowChoice)]);
        highWidth.setTargetValue(highQ[juce::jlimit(0,2,highChoice)]);
    }
    void prepare(double sampleRate, int channels)
    {
        rate=sampleRate;
        for (auto& filter : filters) filter.prepare(channels);
        for (auto& gain : gains) gain.reset(rate,0.03);
        lowFrequency.reset(rate,0.03); highFrequency.reset(rate,0.03);
        lowWidth.reset(rate,0.03); highWidth.reset(rate,0.03);
        reset();
    }
    void reset()
    {
        for (auto& gain : gains) gain.setCurrentAndTargetValue(gain.getTargetValue());
        lowFrequency.setCurrentAndTargetValue(lowFrequency.getTargetValue());
        highFrequency.setCurrentAndTargetValue(highFrequency.getTargetValue());
        lowWidth.setCurrentAndTargetValue(lowWidth.getTargetValue());
        highWidth.setCurrentAndTargetValue(highWidth.getTargetValue());
        for (auto& filter : filters) filter.reset();
        phase=0;
        retune();
    }
    void advance()
    {
        for (auto& gain : gains) gain.getNextValue();
        lowFrequency.getNextValue(); highFrequency.getNextValue();
        lowWidth.getNextValue(); highWidth.getNextValue();
        if (phase++ == 0) retune();
        phase %= 16;
    }
    float processSample(int channel, float x)
    {
        for (auto& filter : filters) x=filter.processSample(channel,x);
        return x;
    }
    double magnitudeDb(double hz) const
    {
        double result=0;
        for (const auto& filter : filters) result+=filter.magnitudeDb(rate,hz);
        return result;
    }
private:
    void retune()
    {
        filters[0].setLowShelf(rate,159,gains[0].getCurrentValue());
        filters[1].setPeak(rate,lowFrequency.getCurrentValue(),lowWidth.getCurrentValue(),gains[1].getCurrentValue());
        filters[2].setPeak(rate,highFrequency.getCurrentValue(),highWidth.getCurrentValue(),gains[2].getCurrentValue());
        filters[3].setHighShelf(rate,566,gains[3].getCurrentValue());
    }
    double rate=48000;
    int phase=0;
    std::array<bassmvrk::Biquad,4> filters;
    std::array<juce::SmoothedValue<float>,4> gains;
    juce::SmoothedValue<float> lowFrequency{551}, highFrequency{1506};
    juce::SmoothedValue<float> lowWidth{0.432f}, highWidth{0.428f};
};
