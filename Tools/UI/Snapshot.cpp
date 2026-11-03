#include "PluginProcessor.h"
#include <iostream>
int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    DarkBassAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    if(argc>2)editor->setSize(624,512);
    const auto picture=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.0f);
    juce::File target=juce::File::getCurrentWorkingDirectory().getChildFile(argc>1?argv[1]:"build/ui-preview.png");
    target.getParentDirectory().createDirectory();
    auto stream=target.createOutputStream();
    if(!stream)return 1;
    stream->setPosition(0);stream->truncate();
    return juce::PNGImageFormat().writeImageToStream(picture,*stream)?0:1;
}
