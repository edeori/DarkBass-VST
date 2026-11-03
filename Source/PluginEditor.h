#pragma once
#include "PluginProcessor.h"
#include "UI/PedalFootswitchButton.h"

class DarkBassAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DarkBassAudioProcessorEditor(DarkBassAudioProcessor&);
    ~DarkBassAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class KnobLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        juce::Image knob;
        void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    } look;
    class FrequencySwitch : public juce::Slider
    {
    public:
        FrequencySwitch();
        void paint(juce::Graphics&) override;
        void mouseUp(const juce::MouseEvent&) override;
    } lowFrequency, highFrequency, attackSwitch, gruntSwitch;
    juce::Image plate;
    juce::Typeface::Ptr headingFont, labelFont;
    std::array<juce::Slider,8> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,8> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowAttachment, highAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment, gruntAttachment;
    witchmvrk::ui::PedalFootswitchButton distortionSwitch, bypassSwitch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> distortionAttachment, bypassAttachment;
    juce::TooltipWindow tooltip{this,700};
    juce::Rectangle<int> bounds(float x, float y, float w, float h) const;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DarkBassAudioProcessorEditor)
};
