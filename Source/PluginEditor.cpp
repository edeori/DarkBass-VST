#include "PluginEditor.h"
#include "DarkBassAssets.h"

namespace
{
const char* ids[]{"drive","character","blend","level","bass","low_mid","high_mid","treble"};
const char* names[]{"DRIVE","CHARACTER","BLEND","LEVEL","BASS","LO MID","HI MID","TREBLE"};
constexpr float centres[]{240,496,750,1008};
juce::Image switchArt()
{
    auto source=juce::ImageCache::getFromMemory(DarkBassAssets::footswitch_png,DarkBassAssets::footswitch_pngSize);
    juce::Image result(juce::Image::ARGB,257,277,true);
    juce::Graphics g(result);
    // Retain the hardware, excluding the source photograph's square backdrop.
    juce::Path outline;
    outline.startNewSubPath(127,7); outline.lineTo(211,48); outline.lineTo(249,164);
    outline.lineTo(206,216); outline.lineTo(127,252); outline.lineTo(48,215);
    outline.lineTo(8,141); outline.lineTo(40,49); outline.closeSubPath();
    g.reduceClipRegion(outline); g.drawImageAt(source,0,0);
    return result;
}
}
void DarkBassAudioProcessorEditor::KnobLookAndFeel::drawRotarySlider(
    juce::Graphics& g,int x,int y,int width,int height,float position,float start,float end,juce::Slider&)
{
    const auto size=(float) juce::jmin(width,height)*0.90f;
    const auto cx=(float)x+(float)width*0.5f, cy=(float)y+(float)height*0.5f;
    juce::DropShadow(juce::Colours::black.withAlpha(0.8f),8,{0,5}).drawForPath(g,
        [&]{juce::Path p;p.addEllipse(cx-size/2,cy-size/2,size,size);return p;}());
    const auto angle=start+position*(end-start);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImageTransformed(knob,juce::AffineTransform::translation(-128,-128)
        .scaled(size/256).rotated(angle).translated(cx,cy));
}
DarkBassAudioProcessorEditor::FrequencySwitch::FrequencySwitch()
{
    setSliderSnapsToMousePosition(false);
    setRange(0,2,1); setSliderStyle(juce::Slider::LinearHorizontal);
    setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}
void DarkBassAudioProcessorEditor::FrequencySwitch::mouseUp(const juce::MouseEvent& e)
{
    if (!e.mouseWasDraggedSinceMouseDown())
        setValue((juce::roundToInt(getValue())+1)%3,juce::sendNotificationSync);
    juce::Slider::mouseUp(e);
}
void DarkBassAudioProcessorEditor::FrequencySwitch::paint(juce::Graphics& g)
{
    auto area=getLocalBounds().toFloat();
    auto base=juce::Rectangle<float>(29,29).withCentre(area.getCentre());
    g.setColour(juce::Colour(0xffc4c1ba));g.fillEllipse(base);
    g.setColour(juce::Colour(0xff101113));g.fillEllipse(base.reduced(2));
    const auto angle=(float)(getValue()-1)*0.6f;
    const auto pivot=base.getCentre();
    const auto tip=pivot+juce::Point<float>(std::sin(angle)*22,-std::cos(angle)*22);
    g.setColour(juce::Colours::black);g.drawLine({pivot.translated(2,2),tip.translated(2,2)},9);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff757575),pivot,juce::Colour(0xffededeb),tip,false));
    g.drawLine({pivot,tip},6);g.fillEllipse(tip.x-3,tip.y-3,6,6);
}
DarkBassAudioProcessorEditor::DarkBassAudioProcessorEditor(DarkBassAudioProcessor& owner)
    : AudioProcessorEditor(owner),
      plate(juce::ImageCache::getFromMemory(DarkBassAssets::FootswitchFree_Marble_Moth_Pedal_Design_png,
                                           DarkBassAssets::FootswitchFree_Marble_Moth_Pedal_Design_pngSize)),
      distortionSwitch(switchArt(),true), bypassSwitch(switchArt())
{
    headingFont=juce::Typeface::createSystemTypefaceFor(DarkBassAssets::oxanium_bold_ttf,DarkBassAssets::oxanium_bold_ttfSize);
    labelFont=juce::Typeface::createSystemTypefaceFor(DarkBassAssets::barlow_condensed_medium_ttf,DarkBassAssets::barlow_condensed_medium_ttfSize);
    // Use only the middle, top-down knob in the supplied design sheet.
    // Mask at render time so the original artwork stays untouched.
    look.knob=juce::Image(juce::Image::ARGB,256,256,true);
    {
        juce::Graphics g(look.knob);
        juce::Path silhouette;
        for(int i=0;i<160;++i)
        {
            const auto a=juce::MathConstants<float>::twoPi*(float)i/160;
            const auto r=108.0f+3.0f*std::cos(10*a);
            const auto point=juce::Point<float>(128+r*std::sin(a),128-r*std::cos(a));
            if(i==0)silhouette.startNewSubPath(point);else silhouette.lineTo(point);
        }
        silhouette.closeSubPath();g.reduceClipRegion(silhouette);
        g.drawImageAt(plate,128-1370,128-534);
    }
    auto& state=owner.getValueTreeState();
    for(size_t i=0;i<knobs.size();++i)
    {
        auto& knob=knobs[i];knob.setLookAndFeel(&look);
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
        knob.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        knob.setName(names[i]);knob.setComponentID(ids[i]);
        knob.setTooltip(juce::String(names[i])+" — drag to adjust; double-click to reset");
        knob.setPopupDisplayEnabled(true,true,this);
        knob.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        knob.onValueChange=[this]{repaint();};
        addAndMakeVisible(knob);
        attachments[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state,ids[i],knob);
    }
    lowFrequency.setName("Low mid frequency");lowFrequency.setComponentID("low_mid_frequency");
    highFrequency.setName("High mid frequency");highFrequency.setComponentID("high_mid_frequency");
    lowFrequency.setTooltip("Low mid: 250 / 500 / 1000 Hz. Click to cycle or drag.");
    highFrequency.setTooltip("High mid: 750 / 1500 / 3000 Hz. Click to cycle or drag.");
    lowFrequency.onValueChange=[this]{repaint();};highFrequency.onValueChange=[this]{repaint();};
    addAndMakeVisible(lowFrequency);addAndMakeVisible(highFrequency);
    lowAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state,"low_mid_frequency",lowFrequency);
    highAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state,"high_mid_frequency",highFrequency);
    attackSwitch.setName("Attack"); attackSwitch.setComponentID("attack");
    gruntSwitch.setName("Grunt"); gruntSwitch.setComponentID("grunt");
    attackSwitch.setTooltip("Attack: Cut / Flat / Boost — high-frequency voicing of the distorted signal. Click to cycle or drag.");
    gruntSwitch.setTooltip("Grunt: Cut / Flat / Boost — low-frequency voicing of the distorted signal. Click to cycle or drag.");
    attackSwitch.onValueChange=[this]{repaint();}; gruntSwitch.onValueChange=[this]{repaint();};
    addAndMakeVisible(attackSwitch); addAndMakeVisible(gruntSwitch);
    attackAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state,"attack",attackSwitch);
    gruntAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state,"grunt",gruntSwitch);
    distortionSwitch.setName("Distortion on/off");distortionSwitch.setComponentID("distortion_enabled");
    bypassSwitch.setName("Effect bypass");bypassSwitch.setComponentID("bypass");
    distortionSwitch.setTooltip("Switch distortion on/off; EQ and Level stay active");
    bypassSwitch.setTooltip("Bypass the entire effect");
    addAndMakeVisible(distortionSwitch);addAndMakeVisible(bypassSwitch);
    distortionAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state,"distortion_enabled",distortionSwitch);
    bypassAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state,"bypass",bypassSwitch);
    setResizable(true,true);getConstrainer()->setFixedAspectRatio(1248.0/1024.0);
    setResizeLimits(624,512,1248,1024);setSize(936,768);
}
DarkBassAudioProcessorEditor::~DarkBassAudioProcessorEditor()
{
    for(auto& knob:knobs)knob.setLookAndFeel(nullptr);
}
juce::Rectangle<int> DarkBassAudioProcessorEditor::bounds(float x,float y,float w,float h) const
{
    const auto scale=(float)getWidth()/1248;
    return juce::Rectangle<float>(x*scale,y*scale,w*scale,h*scale).toNearestInt();
}
void DarkBassAudioProcessorEditor::resized()
{
    for(size_t i=0;i<8;++i)knobs[i].setBounds(bounds(centres[i%4]-80,i<4?161:406,160,160));
    lowFrequency.setBounds(bounds(331,324,68,72));highFrequency.setBounds(bounds(845,324,68,72));
    attackSwitch.setBounds(bounds(462,646,68,72)); gruntSwitch.setBounds(bounds(716,646,68,72));
    for(auto* sw:{&distortionSwitch,&bypassSwitch})
    {
        const auto x=sw==&distortionSwitch?227.0f:1018.0f;
        sw->setBounds(bounds(x-110,640,220,218));
        sw->setPlateAnchors({{0.5f,150.0f/218},{0.5f,37.0f/218},72.0f/220,16.0f/220});
    }
}
void DarkBassAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171819));
    g.addTransform(juce::AffineTransform::scale((float)getWidth()/1248));
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImageAt(plate,0,0);
    // Cover the printed static toggle levers with nearby blank plate texture;
    // the interactive three-position switches are drawn above this layer.
    for (const auto x : {334,848})
        g.drawImage(plate,x,302,63,126,592,180,24,126);

    const auto text=[&](juce::String value,float x,float y,float w,float h,float size,bool heading=false)
    {
        g.setFont(juce::Font(juce::FontOptions(heading?headingFont:labelFont).withHeight(size)));
        g.setColour(juce::Colour(0xffdedcd5));
        g.drawText(value,juce::Rectangle<float>(x,y,w,h),juce::Justification::centred);
    };
    for(size_t i=0;i<8;++i)
    {
        const auto x=centres[i%4];
        text(names[i],x-100,i<4?112:357,200,27,23,true);
        juce::String value;
        if(i==1||i==2)value=juce::String(juce::roundToInt(knobs[i].getValue()*100))+" %";
        else if(i==0)value=juce::String(knobs[i].getValue(),1);
        else value=juce::String(std::abs(knobs[i].getValue())<0.05 ? 0.0 : knobs[i].getValue(),1)+" dB";
        text(value,x-75,i<4?309:554,150,27,21);
    }
    const juce::String lows[]{"250 Hz","500 Hz","1 kHz"}, highs[]{"750 Hz","1.5 kHz","3 kHz"};
    text(lows[juce::roundToInt(lowFrequency.getValue())],306,399,118,23,19);
    text(highs[juce::roundToInt(highFrequency.getValue())],820,399,118,23,19);
    const juce::String voicings[]{"CUT","FLAT","BOOST"};
    text("ATTACK",421,608,150,27,23,true); text("GRUNT",675,608,150,27,23,true);
    text(voicings[juce::roundToInt(attackSwitch.getValue())],421,727,150,25,21);
    text(voicings[juce::roundToInt(gruntSwitch.getValue())],675,727,150,25,21);
    text("DISTORTION",127,845,200,30,22,true);text("ENGAGE",918,845,200,30,22,true);
    text("D A R K B A S S",372,848,500,42,33,true);
    text("M O T H   P R O D U C T I O N",382,891,480,24,17);
}
