#include "PluginProcessor.h"
#include <iostream>
// Render a source excerpt through the actual processor with saved native state.
int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if(argc<6){std::cerr<<"Render state.bin input.wav output.wav startSeconds durationSeconds [drive]\n";return 2;}
    juce::AudioFormatManager formats;formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(juce::File(argv[2])));
    if(!reader)return 3;
    juce::MemoryBlock state;if(!juce::File(argv[1]).loadFileAsData(state))return 4;
    if(auto xml=juce::XmlDocument::parse(state.toString()))
        juce::AudioProcessor::copyXmlToBinary(*xml,state);
    DarkBassAudioProcessor processor;processor.setStateInformation(state.getData(),(int)state.getSize());
    if(argc>6){auto* p=processor.getValueTreeState().getParameter("drive");p->setValueNotifyingHost(p->convertTo0to1((float)std::atof(argv[6])));}
    const auto fs=reader->sampleRate;const auto start=(juce::int64)(std::atof(argv[4])*fs);
    const auto count=(int)std::min((juce::int64)(std::atof(argv[5])*fs),reader->lengthInSamples-start);
    if(count<=0)return 5;
    processor.prepareToPlay(fs,256);const auto latency=processor.getLatencySamples();
    // Prime from two seconds of preceding audio; excerpts are not cold-started.
    const auto warm=std::min(start,(juce::int64)(2*fs));
    juce::AudioBuffer<float> output(2,count);output.clear();juce::MidiBuffer midi;
    for(juce::int64 offset=-warm;offset<count+latency;offset+=256)
    {
        const auto n=(int)std::min((juce::int64)256,count+latency-offset);
        juce::AudioBuffer<float> block(2,n);block.clear();
        reader->read(&block,0,n,start+offset,true,true);processor.processBlock(block,midi);
        for(int i=0;i<n;++i){const auto target=offset+i-latency;if(target>=0&&target<count)
            for(int ch=0;ch<2;++ch)output.setSample(ch,(int)target,block.getSample(ch,i));}
    }
    juce::File file(argv[3]);file.deleteFile();auto stream=file.createOutputStream();if(!stream)return 6;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.release(),fs,2,32,{},0));
    if(!writer||!writer->writeFromAudioSampleBuffer(output,0,count))return 7;
    return 0;
}
