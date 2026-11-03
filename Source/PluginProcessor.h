#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/DarkBassPreamp.h"

class DarkBassAudioProcessor final : public juce::AudioProcessor
{
public:
    DarkBassAudioProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DarkBass"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }
private:
    void process(juce::AudioBuffer<float>&, bool);
    void updateParameters();
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> *drive, *character, *blend, *level, *bypass;
    std::atomic<float> *attack, *grunt;
    std::atomic<float> *distortionEnabled, *bass, *lowMid, *highMid, *treble, *lowMidFrequency, *highMidFrequency;
    DarkBassPreamp preamp;
    juce::dsp::DryWetMixer<float> bypassMixer{1024};
    int maximumBlock = 1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DarkBassAudioProcessor)
};
