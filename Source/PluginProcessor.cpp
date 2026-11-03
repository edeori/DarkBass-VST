#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"drive", 1}, "Drive", NormalisableRange<float>(0, 48, 0.01f), 24));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"character", 1}, "Character", NormalisableRange<float>(0, 1, 0.001f), 0.4f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"blend", 1}, "Blend", NormalisableRange<float>(0, 1, 0.001f), 0.85f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"level", 1}, "Level", NormalisableRange<float>(-24, 24, 0.01f), 0));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass", 1}, "Bypass", false));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{"distortion_enabled", 1}, "Distortion", true));
    for (const auto& entry : {std::pair{"bass", "Bass"}, std::pair{"low_mid", "Low Mid"},
                             std::pair{"high_mid", "High Mid"}, std::pair{"treble", "Treble"}})
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{entry.first, 1}, entry.second,
            NormalisableRange<float>(-12, 12, 0.1f), 0));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"low_mid_frequency", 1}, "Low Mid Frequency",
        StringArray{"250 Hz", "500 Hz", "1 kHz"}, 1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"high_mid_frequency", 1}, "High Mid Frequency",
        StringArray{"750 Hz", "1.5 kHz", "3 kHz"}, 1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"attack", 1}, "Attack",
        StringArray{"Cut", "Flat", "Boost"}, 1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"grunt", 1}, "Grunt",
        StringArray{"Cut", "Flat", "Boost"}, 1));
    return layout;
}
}
DarkBassAudioProcessor::DarkBassAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "DarkBassState", makeParameters())
{
    drive = parameters.getRawParameterValue("drive"); character = parameters.getRawParameterValue("character");
    blend = parameters.getRawParameterValue("blend"); level = parameters.getRawParameterValue("level");
    bypass = parameters.getRawParameterValue("bypass");
    distortionEnabled = parameters.getRawParameterValue("distortion_enabled");
    bass = parameters.getRawParameterValue("bass"); lowMid = parameters.getRawParameterValue("low_mid");
    highMid = parameters.getRawParameterValue("high_mid"); treble = parameters.getRawParameterValue("treble");
    lowMidFrequency = parameters.getRawParameterValue("low_mid_frequency");
    highMidFrequency = parameters.getRawParameterValue("high_mid_frequency");
    attack = parameters.getRawParameterValue("attack"); grunt = parameters.getRawParameterValue("grunt");
}
bool DarkBassAudioProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto channels = layout.getMainInputChannelSet();
    return (channels == juce::AudioChannelSet::mono() || channels == juce::AudioChannelSet::stereo())
        && channels == layout.getMainOutputChannelSet();
}
void DarkBassAudioProcessor::updateParameters()
{
    preamp.setSwitches(juce::roundToInt(attack->load()), juce::roundToInt(grunt->load()));
    preamp.setParameters(drive->load(), character->load(), distortionEnabled->load() > 0.5f ? blend->load() : 0.0f, level->load());
    preamp.toneStack.setParameters(bass->load(), lowMid->load(), highMid->load(), treble->load(),
        juce::roundToInt(lowMidFrequency->load()), juce::roundToInt(highMidFrequency->load()));
}
void DarkBassAudioProcessor::prepareToPlay(double rate, int block)
{
    maximumBlock = juce::jmax(1, block);
    juce::dsp::ProcessSpec spec{rate, (juce::uint32) maximumBlock, (juce::uint32) getTotalNumOutputChannels()};
    preamp.prepare(spec); updateParameters(); preamp.reset();
    setLatencySamples(preamp.latency());
    bypassMixer.prepare(spec);
    bypassMixer.setMixingRule(juce::dsp::DryWetMixingRule::linear);
    bypassMixer.setWetLatency((float) getLatencySamples());
    reset();
}
void DarkBassAudioProcessor::reset()
{
    preamp.reset();
    bypassMixer.setWetMixProportion(bypass->load() > 0.5f ? 0.0f : 1.0f);
    bypassMixer.reset();
}
void DarkBassAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    process(buffer, bypass->load() > 0.5f);
}
void DarkBassAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    process(buffer, true);
}
void DarkBassAudioProcessor::process(juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals guard;
    updateParameters();
    bypassMixer.setWetMixProportion(bypassed ? 0.0f : 1.0f);
    // Hosts may send blocks larger than the advertised maximum. Use prepared storage.
    for (int offset = 0; offset < buffer.getNumSamples(); offset += maximumBlock)
    {
        const auto count = juce::jmin(maximumBlock, buffer.getNumSamples() - offset);
        juce::AudioBuffer<float> view(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), offset, count);
        juce::dsp::AudioBlock<float> block(view);
        bypassMixer.pushDrySamples(block);
        preamp.process(view);
        bypassMixer.mixWetSamples(block);
    }
}
juce::AudioProcessorEditor* DarkBassAudioProcessor::createEditor()
{
    return new DarkBassAudioProcessorEditor(*this);
}
juce::AudioProcessorParameter* DarkBassAudioProcessor::getBypassParameter() const
{
    return parameters.getParameter("bypass");
}
void DarkBassAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    if (auto xml = parameters.copyState().createXml()) copyXmlToBinary(*xml, destination);
}
void DarkBassAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType()))
        {
            auto state = juce::ValueTree::fromXml(*xml);
            // Old four-control sessions restore a neutral EQ and enabled drive,
            // even if a newer session was loaded before them.
            for (auto* parameter : getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter))
                    if (! state.getChildWithProperty("id", ranged->paramID).isValid())
                    {
                        juce::ValueTree child("PARAM");
                        child.setProperty("id", ranged->paramID, nullptr);
                        child.setProperty("value", ranged->convertFrom0to1(ranged->getDefaultValue()), nullptr);
                        state.addChild(child, -1, nullptr);
                    }
            parameters.replaceState(state);
        }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DarkBassAudioProcessor(); }
