#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "CrtDisplay.h"
#include "Win98Controls.h"

class NaviAboutDialog final : public juce::Component
{
public:
    explicit NaviAboutDialog (std::function<void()> onClose) : closeCb (std::move (onClose))
    {
        iconImg = juce::ImageCache::getFromMemory (BinaryData::navi_icon_png, BinaryData::navi_icon_pngSize);
        addAndMakeVisible (okBtn);
        addAndMakeVisible (xBtn);
        okBtn.onClick = [this] { if (closeCb) closeCb(); };
        xBtn.onClick  = [this] { if (closeCb) closeCb(); };
    }

    void resized() override
    {
        auto b = getLocalBounds();
        xBtn.setBounds (b.getRight() - 21, 6, 16, 14);
        okBtn.setBounds (b.getCentreX() - 38, b.getBottom() - 32, 76, 22);
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        g.setColour (navi::w98::face);
        g.fillRect (b);
        navi::w98::drawBevelRaised (g, b, false);

        // Title bar
        auto tb = b.reduced (3).withHeight (19);
        g.setGradientFill (juce::ColourGradient (navi::w98::titleL, (float) tb.getX(), 0.0f,
                                                 navi::w98::titleR, (float) tb.getRight(), 0.0f, false));
        g.fillRect (tb);
        g.setFont (navi::w98::uiFont (11.5f, true));
        g.setColour (navi::w98::titleText);
        g.drawText ("About NAVI.EXE", tb.withTrimmedLeft (6).withTrimmedRight (20), juce::Justification::centredLeft, false);

        if (iconImg.isValid())
            g.drawImageWithin (iconImg, 16, 36, 40, 40, juce::RectanglePlacement::centred);

        g.setColour (navi::w98::textCol);
        g.setFont (navi::w98::uiFont (12.0f, true));
        g.drawText ("NAVI  v1.0  (Wired Audio Terminal)", 66, 34, b.getWidth() - 78, 18, juce::Justification::centredLeft, false);

        g.setFont (navi::w98::uiFont (11.0f, false));
        g.drawFittedText ("Designer: Katuria (2026)\n"
                          "Website:  katuria.fyi\n"
                          "Easter Egg: https://pin.it/43iRnsSB3\n\n"
                          "Enterprise DSP: 2x ADAA Waveshaper, 4th/6th-Order Butterworth Band, "
                          "Dual-Release AGC, G.711/PCM/CVSD Codec & Click/Crackle Engine.",
                          66, 54, b.getWidth() - 78, 92, juce::Justification::topLeft, 7);
    }

private:
    std::function<void()> closeCb;
    juce::Image iconImg;
    navi::Win98Button okBtn { "OK" };
    navi::Win98Button xBtn  { "x" };
};

class NaviJumpscareOverlay final : public juce::Component
{
public:
    NaviJumpscareOverlay()
    {
        scareImg = juce::ImageCache::getFromMemory (BinaryData::easter_scare_jpg, BinaryData::easter_scare_jpgSize);
        setInterceptsMouseClicks (true, true);
    }

    void tick() { ++frame; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        const bool flash = (frame % 7) == 0;
        g.setColour (flash ? juce::Colour (0xff140004) : juce::Colours::black);
        g.fillRect (b);

        if (scareImg.isValid())
        {
            uint32_t s = (uint32_t) (frame * 747796405u + 2891336453u);
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            const int jx = (int) (s % 9u) - 4;
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            const int jy = (int) (s % 9u) - 4;

            auto imgRect = b.withSizeKeepingCentre (360, 360).translated (jx, jy);
            g.drawImageWithin (scareImg, imgRect.getX(), imgRect.getY(), imgRect.getWidth(), imgRect.getHeight(),
                               juce::RectanglePlacement::centred);
        }

        g.setColour (juce::Colour (0x44000000));
        for (int y = 0; y < b.getHeight(); y += 2)
            g.fillRect (0, y, b.getWidth(), 1);
    }

private:
    juce::Image scareImg;
    uint32_t frame = 0;
};

class NaviEditor final : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit NaviEditor (NaviProcessor&);
    ~NaviEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void toggleAbout();
    void handleTitleCloseClick();

    NaviProcessor& proc;
    juce::Image iconImg;

    navi::CrtDisplay crt;
    navi::Win98ModelList modelList;
    navi::Win98Button prevBtn { "< Prev" };
    navi::Win98Button nextBtn { "Next >" };
    navi::Win98Button helpTitleBtn { "?" };
    navi::Win98Button closeTitleBtn { "x" };

    navi::Win98SliderRow mixSlider;
    navi::Win98SliderRow noiseSlider;
    navi::Win98SliderRow clickSlider;
    navi::Win98SliderRow crackleSlider;

    std::unique_ptr<NaviAboutDialog> aboutDlg;
    std::unique_ptr<NaviJumpscareOverlay> scareOverlay;
    int closeClickCount = 0;
    double scareStartMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NaviEditor)
};
