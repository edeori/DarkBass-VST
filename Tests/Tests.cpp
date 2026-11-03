#include "PluginProcessor.h"
#include <iostream>
#include <vector>
#include <limits>
int runUIandEqTests();
int runPedalSwitchTests();
// Exact equality is deliberate for silence, reset and identical DSP paths.
JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE("-Wfloat-equal")
namespace {
using namespace bassmvrk::distortion;
int failures = 0;
void check(bool ok, const char* name, double value = 0) {
    if (!ok) { ++failures; std::cerr << "FAIL " << name << " " << value << "\n"; }
}
template<class E> double sineRms(E& e, double rate, double hz, double amplitude) {
    double power = 0;
    for (int i=0;i<(int)rate;++i) {
        auto y=e.processSample((float)(amplitude*std::sin(2*pi*hz*i/rate)));
        if(i >= (int)rate/2) power += (double)y*y;
    }
    return std::sqrt(power/(rate/2));
}
    void darkmatterDefinitions()
    {
        double residual = 0.0, symmetry = 0.0;
        bool bounded = true, monotone = true;
        double previous = DarkmatterEngine::cmosRail;
        for (int n = 0; n <= 4000; ++n)
        {
            const auto x = -4.0 + n * 0.002;
            const auto y = DarkmatterEngine::cmosInverter (x);
            const auto node = (x + DarkmatterEngine::feedbackRatio * y) / (1.0 + DarkmatterEngine::feedbackRatio);
            residual = std::max (residual, std::abs (y + DarkmatterEngine::cmosRail
                * std::tanh (DarkmatterEngine::cmosOpenLoopGain * node / DarkmatterEngine::cmosRail)));
            symmetry = std::max (symmetry, std::abs (y + DarkmatterEngine::cmosInverter (-x)));
            bounded &= std::isfinite (y) && std::abs (y) <= DarkmatterEngine::cmosRail;
            monotone &= y <= previous + 1e-12;
            previous = y;
        }
        check (residual < 1e-8 && bounded && monotone && symmetry < 1e-10,
               "Darkmatter CMOS feedback equation, rails, monotonicity and symmetry", residual);
        const auto slope = DarkmatterEngine::cmosInverter (1e-7) / 1e-7;
        const auto expected = -DarkmatterEngine::cmosOpenLoopGain / (1.0 + DarkmatterEngine::feedbackRatio
                               * (1.0 + DarkmatterEngine::cmosOpenLoopGain));
        check (std::abs (slope / expected - 1.0) < 1e-6, "Darkmatter CMOS closed-loop small-signal gain", slope);

        for (auto fs : { 44100.0, 192000.0, 384000.0 })
            for (auto second : { false, true })
            {
                const auto r1 = second ? 22000.0 : 10000.0;
                const auto r2 = second ? 47000.0 : 22000.0;
                const auto cg = 1e-9, cf = second ? 2.2e-9 : 1e-9;
                const auto f0 = 1.0 / (2.0 * pi * std::sqrt (r1 * r2 * cg * cf));
                // Bilinear-mapped analogue natural frequency; response = Q.
                const auto hz = fs / pi * std::atan (pi * f0 / fs);
                const auto q = std::sqrt (r1 * r2 * cg * cf) / (cg * (r1 + r2));
                DarkmatterEngine::SallenKey filter;
                filter.prepare (fs, r1, r2, cg, cf);
                double sine = 0.0, cosine = 0.0, energy = 0.0;
                const int count = (int) fs;
                for (int n = 0; n < count; ++n)
                {
                    const auto phase = 2.0 * pi * hz * n / fs;
                    const auto y = filter.process (std::sin (phase));
                    if (n >= count / 2)
                    {
                        sine += y * std::sin (phase);
                        cosine += y * std::cos (phase);
                        energy += 1.0;
                    }
                }
                const auto magnitude = 2.0 * std::hypot (sine, cosine) / energy;
                check (std::abs (magnitude - q) < 0.001, "Darkmatter Sallen-Key gain at natural frequency equals Q", magnitude);
            }
        DarkmatterEngine fat, tight;
        fat.prepare (192000); tight.prepare (192000);
        fat.setParameters (0.5, 0.0); tight.setParameters (0.5, 1.0);
        fat.reset(); tight.reset();
        const auto bassFat = sineRms (fat, 192000, 100, 1e-4);
        const auto bassTight = sineRms (tight, 192000, 100, 1e-4);
        check (bassFat > 5.0 * bassTight, "Darkmatter Character tightens bass before clipping", bassFat / bassTight);
    }
    void darkmatterOutputNetwork()
    {
        const double fs = 192000.0;
        AnalogBiquad notch, lowpass;
        const auto& n = DarkmatterEngine::notchSection;
        const auto& l = DarkmatterEngine::lowpassSection;
        double worst = 0.0;
        for (auto [hz, expectedDb] : { std::pair { 100.0, -5.24 }, std::pair { 700.0, -28.67 },
                                       std::pair { 2000.0, -14.87 }, std::pair { 5000.0, -11.89 } })
        {
            notch.prepare (fs, n[0], n[1], n[2], n[3], n[4], n[5]);
            lowpass.prepare (fs, l[0], l[1], l[2], l[3], l[4], l[5]);
            double energy = 0.0;
            const int count = (int) fs;
            for (int i = 0; i < count; ++i)
            {
                const auto y = lowpass.process (notch.process (std::sin (2.0 * pi * hz * i / fs)));
                if (i >= count / 2) energy += y * y;
            }
            const auto db = 20.0 * std::log10 (std::sqrt (energy / (count - count / 2)) * std::sqrt (2.0));
            worst = std::max (worst, std::abs (db - expectedDb));
        }
        check (worst < 0.1, "Darkmatter post-clip bridged-T matches the nodal solution (max dB error)", worst);
    }

void set(DarkBassAudioProcessor& p, const char* id, float value) {
    auto* parameter = p.getValueTreeState().getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
std::vector<float> render(double rate, int channels, int block, float amplitude, bool bypassed = false) {
    DarkBassAudioProcessor p;
    p.setPlayConfigDetails(channels, channels, rate, 128);
    set(p,"bypass", bypassed ? 1.0f : 0.0f);
    p.prepareToPlay(rate, 128);
    juce::MidiBuffer midi;
    std::vector<float> result;
    for (int pos=0;pos<8192;pos+=block) {
        const int count=std::min(block,8192-pos);
        juce::AudioBuffer<float> audio(channels,count);
        for(int ch=0;ch<channels;++ch) for(int i=0;i<count;++i)
            audio.setSample(ch,i,amplitude*(float)std::sin(2*pi*110*(pos+i)/rate));
        p.processBlock(audio,midi);
        for(int i=0;i<count;++i) {
            const auto x=audio.getSample(0,i);
            check(std::isfinite(x) && std::abs(x)<20,"finite output");
            if(channels==2) check(x==audio.getSample(1,i),"stereo symmetry");
            result.push_back(x);
        }
    }
    if(bypassed) for(int i=p.getLatencySamples();i<(int)result.size();++i)
        check(std::abs(result[(size_t)i]-amplitude*(float)std::sin(2*pi*110*(i-p.getLatencySamples())/rate))<1e-6,"latency-aligned bypass");
    return result;
}
template <typename Engine>
void engineContract (const char* label)
    {
        bool finite = true, repeatable = true, partitioned = true, silence = true;
        double peak = 0.0;
        for (auto fs : { 44100.0, 48000.0, 96000.0, 192000.0, 384000.0 })
        {
            Engine engine;
            engine.prepare (fs);
            engine.setParameters (1.0, 1.0);
            engine.reset();
            for (int n = 0; n < 1000; ++n) silence &= engine.processSample (0.0f) == 0.0f;
            std::vector<float> first (6000), second (6000);
            for (int pass = 0; pass < 2; ++pass)
            {
                engine.setParameters (1.0, 1.0);
                engine.reset();
                auto& out = pass == 0 ? first : second;
                for (int n = 0; n < (int) out.size(); ++n)
                {
                    if (n % 17 == 0) engine.setParameters (n % 34 == 0 ? 0.0 : 1.0, n % 51 == 0 ? 0.0 : 1.0);
                    out[(size_t) n] = engine.processSample ((float) (16.0 * std::sin (n * 0.73)));
                    finite &= std::isfinite (out[(size_t) n]);
                    peak = std::max (peak, std::abs ((double) out[(size_t) n]));
                }
            }
            repeatable &= first == second;

            // Repeated host settings at different block sizes must not
            // restart parameter ramps. Schedule change at the same sample.
            Engine a, b;
            a.prepare (fs); b.prepare (fs);
            for (int n = 0; n < 6000; ++n)
            {
                if (n == 0 || n == 1000) a.setParameters (0.8, n == 0 ? 0.2 : 0.7);
                if (n % 37 == 0 || n == 1000) b.setParameters (0.8, n < 1000 ? 0.2 : 0.7);
                const auto x = (float) (0.1 * std::sin (n * 0.12));
                partitioned &= a.processSample (x) == b.processSample (x);
            }
            engine.processSample (std::numeric_limits<float>::quiet_NaN());
            finite &= std::isfinite (engine.processSample (0.0f));
        }
        std::printf ("Engine: %s\n", label);
        check (finite && peak < 4.0, "extreme inputs/automated settings finite and bounded", peak);
        check (silence, "zero-input silence");
        check (repeatable, "reset is deterministic");
        check (partitioned, "parameter ramps independent of host block partition");

        Engine low, high;
        low.prepare (192000); high.prepare (192000);
        low.setParameters (0.0, 0.5); high.setParameters (1.0, 0.5);
        low.reset(); high.reset();
        const auto quiet = sineRms (low, 192000, 1000, 0.03);
        const auto loud = sineRms (high, 192000, 1000, 0.03);
        // A fuzz is already saturated at minimum Drive: Drive then reshapes
        // the waveform instead of raising its level. Either counts, measured
        // as the RMS difference of the two RMS-normalised outputs (0 = same shape).
        low.reset(); high.reset();
        double shape = 0.0;
        for (int n = 0; n < 192000; ++n)
        {
            const auto x = (float) (0.03 * std::sin (2.0 * pi * 1000.0 * n / 192000.0));
            const auto d = high.processSample (x) / loud - low.processSample (x) / quiet;
            if (n >= 96000) shape += d * d;
        }
        shape = std::sqrt (shape / 96000.0);
        check (loud > quiet * 2.0 || shape > 0.3, "Drive has substantial audible-range effect (RMS ratio)", loud / quiet);
        std::printf ("       normalised waveform change: %.3f\n", shape);
    }

template <typename Engine>
void extendedDriveHarmonics (const char* label, double previousThd,
                            double hz = 80.0, double minimumThd = 0.15)
{
    for (const double fs : { 176400.0, 192000.0, 384000.0 })
    {
        Engine engine;
        engine.prepare (fs); engine.setParameters (1.0, 0.5); engine.reset();
        double power = 0.0, real = 0.0, imag = 0.0;
        const int count = (int) fs / 2;
        for (int n = 0; n < count * 2; ++n)
        {
            const auto phase = 2.0 * pi * hz * n / fs;
            const auto y = engine.processSample ((float) (0.01 * std::sin (phase)));
            if (n >= count)
            {
                power += y * y;
                real += y * std::cos (phase); imag += y * std::sin (phase);
            }
        }
        const auto fundamentalPower = 2.0 * (real * real + imag * imag) / (count * (double) count);
        const auto thd = std::sqrt (std::max (0.0, power / count - fundamentalPower) / fundamentalPower);
        check (std::isfinite (thd) && thd > std::max (minimumThd, previousThd * 1.5), label, thd);
    }
}

} // namespace
int main() {
    juce::ScopedJuceInitialiser_GUI juceInit;
    failures += runUIandEqTests();
    failures += runPedalSwitchTests();
    darkmatterDefinitions(); darkmatterOutputNetwork();
    engineContract<DarkmatterEngine>("Darkmatter legacy extension");
    struct PedalEngine : DarkmatterEngine
    {
        void setParameters(double d,double c){DarkmatterEngine::setParameters(d,c,true);}
    };
    engineContract<PedalEngine>("Darkmatter pedal calibration");
    extendedDriveHarmonics<DarkmatterEngine>("retains maximum-drive low-note harmonics",0.000757,80,0.40);
    for(double rate:{44100.0,48000.0,96000.0}) for(int channels:{1,2}) {
        const auto reference=render(rate,channels,128,.2f);
        for(int block:{1,17,511}) {
            const auto split=render(rate,channels,block,.2f);
            double worst=0;
            for(size_t i=0;i<split.size();++i) worst=std::max(worst,(double)std::abs(split[i]-reference[i]));
            check(worst<1e-6,"block partition and oversized host block",worst);
        }
        const auto silence=render(rate,channels,127,0);
        check(std::all_of(silence.begin(),silence.end(),[](float x){return x==0;}),"exact silence");
        render(rate,channels,511,4); render(rate,channels,17,.2f,true);
        check(reference==render(rate,channels,128,.2f),"deterministic prepare");
    }
    DarkmatterEngine engine;
    engine.prepare(192000); engine.setParameters(.8,.4); engine.reset();
    check(engine.processSample(std::numeric_limits<float>::infinity())==0,"engine nonfinite guard");
    DarkBassAudioProcessor p, restored;
    set(p,"drive",43); set(p,"character",.72f); set(p,"blend",.31f); set(p,"level",-7); set(p,"bypass",1);
    juce::MemoryBlock state; p.getStateInformation(state);
    restored.setStateInformation(state.getData(),(int)state.getSize());
    for(auto id:{"drive","character","blend","level","bypass"})
        check(std::abs(p.getValueTreeState().getRawParameterValue(id)->load()-restored.getValueTreeState().getRawParameterValue(id)->load())<1e-6,"parameter state round trip");
    restored.setStateInformation("invalid",7);
    check(restored.getValueTreeState().getRawParameterValue("drive")->load()==43,"invalid state ignored");
    // Host bypass callback must settle to the same delayed dry path, while
    // automation keeps the wet engine warm and latency remains fixed.
    p.prepareToPlay(48000,128);
    const auto latency=p.getLatencySamples();
    juce::MidiBuffer midi;
    for(int block=0;block<100;++block) {
        set(p,"drive",block%2 ? 48.0f : 0.0f);
        set(p,"character",block%3 ? 0.0f : 1.0f);
        juce::AudioBuffer<float> audio(2,128);
        for(int ch=0;ch<2;++ch) for(int n=0;n<128;++n)
            audio.setSample(ch,n,.2f*(float)std::sin(.03*(block*128+n)));
        p.processBlockBypassed(audio,midi);
        if(block>20) for(int n=0;n<128;++n)
            check(std::abs(audio.getSample(0,n)-.2f*(float)std::sin(.03*(block*128+n-latency)))<1e-6,"host bypass callback aligned dry");
        check(p.getLatencySamples()==latency,"automation preserves latency");
    }
    juce::AudioBuffer<float> empty(2,0); p.processBlock(empty,midi);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    check(editor!=nullptr,"pedal editor creation");
    std::cout << "Failures: " << failures << "\n";
    return failures==0 ? 0 : 1;
}

JUCE_END_IGNORE_WARNINGS_GCC_LIKE
