#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Distortion/DarkmatterEngine.h"
#include <array>
#include "ToneStack.h"
#include "PedalVoicing.h"

// Pedal-calibrated full-band path. Fixed wet gain preserves the level-dependent
// saturation/envelope instead of normalising it back to the DI. See
// docs/IMPERIUM-CALIBRATION.md for the matched-state DI/DG validation.
class DarkBassPreamp
{
public:
    ToneStack toneStack;
    void setSwitches(int attack, int grunt) { voicing.setParameters(attack, grunt); }
    void setParameters(float drive, float character, float blendValue, float levelDb)
    {
        for (auto& engine : engines) engine.setParameters(drive / 48.0, character, true);
        blend.setTargetValue(blendValue);
        level.setTargetValue(juce::Decibels::decibelsToGain(levelDb));
    }
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
            spec.numChannels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        oversampling->initProcessing(spec.maximumBlockSize);
        for (auto& engine : engines) engine.prepare(spec.sampleRate * 4.0);
        voicing.prepare(spec.sampleRate * 4.0, (int) spec.numChannels);
        toneStack.prepare(spec.sampleRate, (int) spec.numChannels);
        blend.reset(spec.sampleRate * 4.0, 0.03);
        level.reset(spec.sampleRate, 0.03);
        dcCoefficient = (float) std::exp(-juce::MathConstants<double>::twoPi * 5.0 / spec.sampleRate);
        reset();
    }
    void reset()
    {
        if (oversampling) oversampling->reset();
        for (auto& engine : engines) engine.reset();
        voicing.reset();
        toneStack.reset();
        blend.setCurrentAndTargetValue(blend.getTargetValue());
        level.setCurrentAndTargetValue(level.getTargetValue());
        previousInput.fill(0); previousOutput.fill(0);
    }
    int latency() const { return oversampling ? juce::roundToInt(oversampling->getLatencyInSamples()) : 0; }
    void process(juce::AudioBuffer<float>& buffer)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        auto up = oversampling->processSamplesUp(block);
        for (size_t n = 0; n < up.getNumSamples(); ++n)
        {
            voicing.advance();
            std::array<float, 2> dry{}, wet{};
            for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
            {
                dry[ch] = up.getSample((int) ch, (int) n);
                wet[ch] = engines[ch].processSample(voicing.processSample((int)ch, dry[ch]));
            }
            // Fixed recovery gain; the manual Level remains independent.
            constexpr auto gain = 0.34f;
            const auto mix = blend.getNextValue();
            for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
                up.setSample((int) ch, (int) n, dry[ch] + mix * (wet[ch] * gain - dry[ch]));
        }
        oversampling->processSamplesDown(block);
        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            toneStack.advance();
            const auto gain = level.getNextValue();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                const auto x = buffer.getSample(ch, n);
                const auto y = x - previousInput[(size_t) ch] + dcCoefficient * previousOutput[(size_t) ch];
                previousInput[(size_t) ch] = x; previousOutput[(size_t) ch] = y;
                buffer.setSample(ch, n, toneStack.processSample(ch, y) * gain);
            }
        }
    }
private:
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    std::array<bassmvrk::distortion::DarkmatterEngine, 2> engines;
    PedalVoicing voicing;
    juce::SmoothedValue<float> blend{0.85f}, level{1.0f};
    std::array<float, 2> previousInput{}, previousOutput{};
    float dcCoefficient = 0;
};
