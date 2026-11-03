#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace witchmvrk::ui
{
// Shared bypass footswitch and LED for both pedal pages. False = engaged.
class PedalFootswitchButton final : public juce::ToggleButton
{
public:
    explicit PedalFootswitchButton (const juce::Image& sourceArt, bool onWhenToggled = false)
        : art (sourceArt), activeWhenToggled (onWhenToggled)
    {
        setClickingTogglesState (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    struct PlateAnchors
    {
        juce::Point<float> buttonCentre, ledCentre; // fractions of component width/height
        float buttonDiameter, ledDiameter;         // fractions of component width
    };
    void setPlateAnchors (PlateAnchors anchors) { plateAnchors = anchors; repaint(); }
    // Call after setBounds: retain exact artwork coordinates despite integer
    // component bounds, instead of scaling rounded bounds a second time.
    void setPlatePixelAnchors (juce::Point<float> button, juce::Point<float> led,
                               float buttonDiameter, float ledDiameter)
    {
        if (getWidth() <= 0 || getHeight() <= 0) return;
        setPlateAnchors ({ { button.x / getWidth(), button.y / getHeight() },
                          { led.x / getWidth(), led.y / getHeight() },
                          buttonDiameter / getWidth(), ledDiameter / getWidth() });
    }
    juce::Rectangle<float> getPlateButtonBounds() const
    {
        if (! plateAnchors) return {};
        return juce::Rectangle<float> (getWidth() * plateAnchors->buttonDiameter,
                                       getWidth() * plateAnchors->buttonDiameter)
            .withCentre ({ getWidth() * plateAnchors->buttonCentre.x, getHeight() * plateAnchors->buttonCentre.y });
    }
    juce::Point<float> getPlateLedCentre() const
    {
        if (! plateAnchors) return {};
        return { getWidth() * plateAnchors->ledCentre.x, getHeight() * plateAnchors->ledCentre.y };
    }
    void paintButton (juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override
    {
        // The component includes enough transparent space above the original
        // 252x220 design area to contain the LED glow. `resized()` expands all
        // pedal instances by the same 42 design pixels, so the original hardware
        // location remains unchanged while the whole visual paints in front of
        // neighbouring controls.
        const auto localBounds = getLocalBounds().toFloat();
        const auto topPadding = localBounds.getWidth() / 6.0f; // 42 / 252
        const auto area = localBounds.withTrimmedTop (topPadding);
        const auto switchArea = area.reduced (area.getWidth() * 0.14f, area.getHeight() * 0.04f)
                                     .withTrimmedBottom (area.getHeight() * 0.245f);
        auto imageArea = isButtonDown ? switchArea.translated (0.0f, area.getHeight() * 0.0008f)
                                            : switchArea;
        // Explicit artwork anchors change placement, not the shared hardware.
        // Use the same bitmap-to-cap ratio as the standard pedal switches.
        if (plateAnchors)
        {
            const auto button = getPlateButtonBounds();
            const auto imageSize = button.getWidth() / 0.56f;
            imageArea = juce::Rectangle<float> (imageSize, imageSize).withCentre (button.getCentre());
            if (isButtonDown) imageArea.translate (0.0f, area.getHeight() * 0.0008f);
        }
        if (art.isValid())
        {
            const auto bitmapScale = juce::jmin (imageArea.getWidth() / art.getWidth(),
                                                 imageArea.getHeight() / art.getHeight());
            // The metal rings are centred at (126.75,128.75) in the 257x277
            // bitmap, not at the image midpoint. Align the visible hardware.
            g.drawImageTransformed (art, juce::AffineTransform::translation (-126.75f, -128.75f)
                .scaled (bitmapScale).translated (imageArea.getCentreX(), imageArea.getCentreY()));
        }

        const auto defaultSize = juce::jmin (switchArea.getWidth(), switchArea.getHeight()) * 0.56f;
        const auto hardware = plateAnchors ? getPlateButtonBounds()
            : juce::Rectangle<float> (defaultSize, defaultSize).withCentre (switchArea.getCentre());
        const auto hardwareSize = hardware.getWidth();
        g.setColour (juce::Colours::black.withAlpha (0.92f));
        g.fillEllipse (hardware.expanded (2.0f));
        juce::ColourGradient metal (juce::Colour (0xffaa9c88), hardware.getX(), hardware.getY(),
                                    juce::Colour (0xff39322c), hardware.getX(), hardware.getBottom(), false);
        g.setGradientFill (metal);
        g.fillEllipse (hardware);
        g.setColour (juce::Colour (0xff171411));
        g.fillEllipse (hardware.reduced (hardwareSize * 0.13f));
        juce::ColourGradient capMetal (juce::Colour (0xff968b7a), hardware.getX(), hardware.getY(),
                                       juce::Colour (0xff49423a), hardware.getX(), hardware.getBottom(), false);
        g.setGradientFill (capMetal);
        g.fillEllipse (hardware.reduced (hardwareSize * 0.23f));
        g.setColour (juce::Colours::white.withAlpha (isMouseOverButton ? 0.19f : 0.12f));
        g.drawEllipse (hardware.reduced (hardwareSize * 0.24f), 0.8f);

        // Bypass: false means engaged. Hold/Freeze uses true means active.
        const auto effectIsOn = activeWhenToggled ? getToggleState() : ! getToggleState();
        const auto ledCentre = plateAnchors ? getPlateLedCentre() : juce::Point<float> (area.getCentreX(),
                                                   area.getY() - area.getHeight() * 0.08f);
        const auto ledRadius = plateAnchors ? getWidth() * plateAnchors->ledDiameter : area.getWidth() * 0.077f;
        if (effectIsOn)
        {
            g.setColour (juce::Colour (0x55d92931));
            g.fillEllipse (juce::Rectangle<float> (ledRadius * 2.5f, ledRadius * 2.5f).withCentre (ledCentre));
            g.setColour (juce::Colour (0xffec2932));
        }
        else
        {
            g.setColour (juce::Colour (0xff3c1819));
        }
        g.fillEllipse (juce::Rectangle<float> (ledRadius, ledRadius).withCentre (ledCentre));
    }

private:
    std::optional<PlateAnchors> plateAnchors;
    juce::Image art;
    const bool activeWhenToggled;
};
}
