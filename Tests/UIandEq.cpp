#include "PluginEditor.h"
#include <iostream>

int runUIandEqTests();
int runUIandEqTests()
{
    int failures=0;
    const auto check=[&](bool ok,const char* message){if(!ok){++failures;std::cerr<<"FAIL "<<message<<"\n";}};
    for(auto rate:{44100.0,48000.0,96000.0})
    {
        ToneStack eq;eq.prepare(rate,2);
        for(auto hz:{30.0,100.0,500.0,1500.0,5000.0,15000.0})check(std::abs(eq.magnitudeDb(hz))<1e-7,"flat EQ unity response");
        for(int choice=0;choice<3;++choice)for(auto gain:{-12.0f,12.0f})
        {
            const double low[]{376,551,1106}, high[]{705,1506,3111};
            eq.setParameters(0,gain,0,0,choice,1);eq.reset();
            check(std::abs(eq.magnitudeDb(low[choice])-gain)<1e-5,"low mid gain at selected centre");
            eq.setParameters(0,0,gain,0,1,choice);eq.reset();
            check(std::abs(eq.magnitudeDb(high[choice])-gain)<1e-5,"high mid gain at selected centre");
        }
        eq.setParameters(12,0,0,0,1,1);eq.reset();
        check(std::abs(eq.magnitudeDb(159)-6)<1e-5 && eq.magnitudeDb(20)>11.9,"measured bass shelf corner and low-frequency gain");
        eq.setParameters(0,0,0,-12,1,1);eq.reset();
        check(std::abs(eq.magnitudeDb(566)+6)<1e-5,"measured treble shelf midpoint");
        // Preserve the original cookbook definitions independently of the pedal fit.
        bassmvrk::Biquad cookbook;
        cookbook.setLowShelf(rate,100,12);
        check(std::abs(cookbook.magnitudeDb(rate,100)-6)<1e-5,"RBJ 100 Hz shelf definition");
        cookbook.setHighShelf(rate,5000,-12);
        check(std::abs(cookbook.magnitudeDb(rate,5000)+6)<1e-5,"RBJ 5 kHz shelf definition");
        // Exercise parameter changes at audio rate and stereo state isolation.
        for(int n=0;n<20000;++n)
        {
            if(n%997==0)eq.setParameters(n%2?12:-12,n%3?12:-12,n%5?12:-12,n%7?12:-12,n%3,(n/3)%3);
            eq.advance();
            check(std::isfinite(eq.processSample(0,0.2f*(float)std::sin(n*.13))),"EQ automation finite");
            check(std::abs(eq.processSample(1,0))<1e-12,"EQ has independent stereo state");
        }
    }
    // Independent relative hardware anchors (H1 ratios, 2026-11-03 captures).
    // Gains here are fitted amplitudes, not inferred physical knob mappings.
    // Subtract only the documented broadband nuisance offset; tolerate capture
    // noise and the simple RBJ approximation, not the old narrow-band response.
    struct Capture { int band, choice; float gain; double offset; std::array<double,3> hz, db; };
    const Capture captures[]{
        {0,1,2.642f,.416,{100,250,500},{2.75,.83,.52}},       // 02 / 03
        {1,1,4.301f,.025,{250,500,1000},{2.77,4.30,3.30}},   // 04 / 03
        {1,0,3.976f,.312,{250,500,1000},{3.77,4.09,2.28}},   // 05 / 03
        {1,2,4.667f,.460,{500,1000,3000},{3.30,5.05,2.59}},  // 06 / 03
        {2,1,4.500f,0,{500,1000,3000},{1.95,4.04,3.11}},    // 08 / 07
        {2,0,3.886f,.231,{250,500,1000},{1.73,3.69,3.75}},   // 09 / 07
        {2,2,4.373f,-.041,{1000,3000,8000},{1.67,4.32,2.20}},// 10 / 07
        {3,1,2.871f,-.038,{500,1000,3000},{1.26,2.15,2.91}}  // 12 / 11
    };
    for(const auto& capture:captures)
    {
        ToneStack eq; eq.prepare(48000,1);
        std::array<float,4> gains{}; gains[(size_t)capture.band]=capture.gain;
        eq.setParameters(gains[0],gains[1],gains[2],gains[3],capture.choice,capture.choice); eq.reset();
        for(size_t i=0;i<3;++i)
            check(std::abs(eq.magnitudeDb(capture.hz[i])-(capture.db[i]-capture.offset))<.45,
                  "EQ follows coherent relative pedal measurement anchors");
    }
    DarkBassAudioProcessor processor;
    auto& state=processor.getValueTreeState();
    const auto set=[&](const char* id,float value){auto* p=state.getParameter(id);p->setValueNotifyingHost(p->convertTo0to1(value));};
    const auto get=[&](const char* id){return state.getRawParameterValue(id)->load();};
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    for(const auto* id:{"drive","character","blend","level","bass","low_mid","high_mid","treble","low_mid_frequency","high_mid_frequency","attack","grunt"})
    {
        auto* slider=dynamic_cast<juce::Slider*>(editor->findChildWithID(id));
        check(slider!=nullptr,"all continuous/discrete controls exist");
        if(slider)
        {
            const auto value=slider->getMaximum();slider->setValue(value,juce::sendNotificationSync);
            check(std::abs(get(id)-value)<1e-5,"UI control writes parameter");
            set(id,(float)slider->getMinimum());
            check(std::abs(slider->getValue()-slider->getMinimum())<1e-5,"host automation updates UI");
            check(editor->getLocalBounds().contains(slider->getBounds()),"control within editor");
        }
    }
    for(const auto* id:{"bypass","distortion_enabled"})
    {
        auto* button=dynamic_cast<juce::ToggleButton*>(editor->findChildWithID(id));
        check(button!=nullptr,"both footswitches exist");
        if(button){button->setToggleState(true,juce::sendNotificationSync);check(get(id)>0.5f,"footswitch writes parameter");
            set(id,0);check(!button->getToggleState(),"automation updates footswitch LED state");}
    }
    set("bass",7.2f);set("low_mid",-5);set("high_mid",3);set("treble",-9);
    set("low_mid_frequency",2);set("high_mid_frequency",0);set("distortion_enabled",0);set("attack",2);set("grunt",0);
    juce::MemoryBlock saved;processor.getStateInformation(saved);
    DarkBassAudioProcessor restored;restored.setStateInformation(saved.getData(),(int)saved.getSize());
    for(auto* id:{"bass","low_mid","high_mid","treble","low_mid_frequency","high_mid_frequency","distortion_enabled","attack","grunt"})
        check(std::abs(get(id)-restored.getValueTreeState().getRawParameterValue(id)->load())<1e-5,"new controls state round trip");
    auto legacy=state.copyState();
    for(auto* id:{"bass","low_mid","high_mid","treble","low_mid_frequency","high_mid_frequency","distortion_enabled","attack","grunt"})
        legacy.removeChild(legacy.getChildWithProperty("id",id),nullptr);
    juce::MemoryBlock old;juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(),old);
    processor.setStateInformation(old.getData(),(int)old.getSize());
    check(std::abs(get("bass"))<1e-6 && std::abs(get("treble"))<1e-6 && get("distortion_enabled")>.5f && std::abs(get("low_mid_frequency")-1)<1e-6,"legacy state restores neutral defaults");
    check(get("attack")==1 && get("grunt")==1,"legacy sessions default both voicing switches to Flat");
    editor->setSize(624,512);
    for(auto* child:editor->getChildren())check(editor->getLocalBounds().contains(child->getBounds()),"minimum size contains controls");

    // Distortion-off must retain EQ and level; global bypass must isolate both.
    const auto render=[&](float gain,bool bypassed)
    {
        set("distortion_enabled",0);set("bass",gain);set("level",0);set("bypass",bypassed?1.0f:0.0f);
        processor.prepareToPlay(48000,128);
        juce::MidiBuffer midi;double power=0;
        for(int block=0;block<200;++block)
        {
            juce::AudioBuffer<float> audio(2,128);
            for(int n=0;n<128;++n)for(int ch=0;ch<2;++ch)audio.setSample(ch,n,0.1f*(float)std::sin(juce::MathConstants<double>::twoPi*50*(block*128+n)/48000));
            processor.processBlock(audio,midi);
            if(block>100)for(int n=0;n<128;++n)power+=std::pow(audio.getSample(0,n),2);
        }
        return power;
    };
    const auto flat=render(0,false),boosted=render(12,false);
    check(boosted>flat*8,"distortion off retains active bass EQ");
    check(std::abs(render(0,true)-render(12,true))<1e-8,"global bypass isolates EQ");
    return failures;
}
