#include "PluginProcessor.h"
#include <iostream>

int runPedalSwitchTests();
int runPedalSwitchTests()
{
    int failures=0;
    const auto check=[&](bool ok,const char* message){if(!ok){++failures;std::cerr<<"FAIL "<<message<<"\n";}};
    // Hardware H1 magnitude ratios versus capture 17; no global level removal.
    // Exclude the unreliable sub-200 Hz band, especially capture 21.
    const double hz[]{200,500,1000,3000,5000};
    const double measured[4][5]{{-1.385,-1.744,-1.806,-2.211,-2.603},
        {4.163,5.709,7.432,10.849,12.096}, {8.536,5.350,3.213,.722,.376},
        {-11.343,-9.678,-9.887,-5.156,-3.540}};
    for(auto rate:{44100.0,48000.0,96000.0})
    {
        for(int row=0;row<4;++row)
        {
            PedalVoicing v; v.setParameters(row==0?0:row==1?2:1,row==2?2:row==3?0:1);
            v.prepare(rate*4,2);
            for(int n=0;n<5;++n)
                check(std::abs(v.magnitudeDb(hz[n])-measured[row][n])<1.2,"switch follows relative pedal spectrum");
            // Verify the real sample path, rather than only coefficient display.
            double energy=0;
            for(int n=0;n<(int)rate;++n)
            {
                v.advance();
                const auto y=v.processSample(0,(float)std::sin(2*juce::MathConstants<double>::pi*1000*n/(rate*4)));
                if(n>(int)rate/2)energy+=y*y;
                check(v.processSample(1,0)==0,"switch filter stereo isolation");
            }
            const auto db=10*std::log10(energy/(rate/4));
            check(std::abs(db-v.magnitudeDb(1000))<.08,"rendered switch response agrees with coefficients");
        }
        PedalVoicing flat; flat.setParameters(1,1);flat.prepare(rate*4,2);
        for(int n=0;n<1000;++n)
        {
            const auto x=(float)std::sin(n*.31);flat.advance();
            check(flat.processSample(0,x)==x,"Flat Flat exactly preserves legacy samples");
        }
        // All combinations, hot input, rapid automation and reset remain finite.
        for(int a=0;a<3;++a)for(int g=0;g<3;++g)
        {
            flat.setParameters(a,g);
            for(int n=0;n<16000;++n){flat.advance();check(std::isfinite(flat.processSample(0,4*(float)std::sin(n*.1))),"switch automation finite");}
            flat.reset();
            check(flat.processSample(0,0)==0,"switch reset clears tail");
        }
    }
    const auto render=[](int attack,int grunt,int block,bool disabled,bool bypass,float blend,float amplitude=.002f)
    {
        DarkBassAudioProcessor p;
        auto& s=p.getValueTreeState();
        const auto set=[&](const char* id,float value){auto* param=s.getParameter(id);param->setValueNotifyingHost(param->convertTo0to1(value));};
        set("attack",(float)attack);set("grunt",(float)grunt);set("blend",blend);
        set("drive",43.81f); // Match the measured Imperium high-drive state.
        set("distortion_enabled",disabled?0.0f:1.0f);set("bypass",bypass?1.0f:0.0f);
        p.prepareToPlay(48000,128);
        std::vector<float> result;juce::MidiBuffer midi;
        for(int offset=0;offset<8192;offset+=block)
        {
            const auto count=std::min(block,8192-offset);juce::AudioBuffer<float> audio(2,count);
            for(int ch=0;ch<2;++ch)for(int n=0;n<count;++n)
                audio.setSample(ch,n,amplitude*(float)(std::sin(.013*(n+offset))+std::sin(.37*(n+offset))));
            p.processBlock(audio,midi);
            for(int n=0;n<count;++n)result.push_back(audio.getSample(0,n));
        }
        return result;
    };
    const auto reference=render(2,0,128,false,false,1);
    for(int block:{1,17,511})
    {
        const auto other=render(2,0,block,false,false,1);double worst=0;
        for(size_t i=0;i<other.size();++i)worst=std::max(worst,(double)std::abs(reference[i]-other[i]));
        check(worst<1e-6,"voicing independent of host block partition");
    }
    check(render(0,2,128,true,false,1)==render(1,1,128,true,false,1),"distortion off isolates voicing");
    check(render(2,0,128,false,false,0)==render(1,1,128,false,false,0),"Blend zero isolates voicing");
    check(render(2,2,128,false,true,1)==render(1,1,128,false,true,1),"global bypass isolates voicing");
    check(reference!=render(1,1,128,false,false,1),"processor routes voicing controls to wet audio");
    const auto power=[](const std::vector<float>& samples)
    {
        double sum=0;for(size_t i=samples.size()/2;i<samples.size();++i)sum+=samples[i]*samples[i];return sum;
    };
    const auto quietRatio=power(render(1,2,128,false,false,1,1e-5f))/power(render(1,1,128,false,false,1,1e-5f));
    const auto loudRatio=power(render(1,2,128,false,false,1,.1f))/power(render(1,1,128,false,false,1,.1f));
    std::cout<<"Grunt saturation contrast dB: "<<10*std::log10(quietRatio/loudRatio)<<"\n";
    check(std::abs(10*std::log10(quietRatio/loudRatio))>1.0,
          "Grunt shapes level-dependent saturation, not only output EQ");
    return failures;
}
