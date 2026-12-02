#include "PluginEditor.h"

NaviEditor::NaviEditor (NaviProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      crt (p),
      modelList (p.apvts),
      mixSlider (p.apvts, navi::pid::mix, "Mix"),
      noiseSlider (p.apvts, navi::pid::noise, "Noise"),
      clickSlider (p.apvts, navi::pid::click, "Click"),
      crackleSlider (p.apvts, navi::pid::crackle, "Crackle")
{
    iconImg = juce::ImageCache::getFromMemory (BinaryData::navi_icon_png, BinaryData::navi_icon_pngSize);

    addAndMakeVisible (crt);
    addAndMakeVisible (modelList);
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);
    addAndMakeVisible (helpTitleBtn);
    addAndMakeVisible (closeTitleBtn);
    addAndMakeVisible (mixSlider);
    addAndMakeVisible (noiseSlider);
    addAndMakeVisible (clickSlider);
    addAndMakeVisible (crackleSlider);

    prevBtn.onClick = [this] { modelList.stepModel (-1); };
    nextBtn.onClick = [this] { modelList.stepModel (+1); };
    helpTitleBtn.onClick  = [this] { toggleAbout(); };
    closeTitleBtn.onClick = [this] { handleTitleCloseClick(); };

    setSize (516, 420);
    startTimerHz (30);
}

NaviEditor::~NaviEditor()
{
    stopTimer();
}

void NaviEditor::toggleAbout()
{
    if (aboutDlg != nullptr)
    {
        aboutDlg.reset();
        return;
    }
    aboutDlg = std::make_unique<NaviAboutDialog> ([this]
    {
        aboutDlg.reset();
    });
    addAndMakeVisible (*aboutDlg);
    aboutDlg->setBounds (getLocalBounds().withSizeKeepingCentre (356, 192));
}

void NaviEditor::handleTitleCloseClick()
{
    if (scareOverlay != nullptr)
        return;

    if (++closeClickCount >= 3)
    {
        closeClickCount = 0;
        aboutDlg.reset();
        scareOverlay = std::make_unique<NaviJumpscareOverlay>();
        addAndMakeVisible (*scareOverlay);
        scareOverlay->setBounds (getLocalBounds());
        scareOverlay->toFront (false);
        scareStartMs = juce::Time::getMillisecondCounterHiRes();
        proc.triggerScare();
    }
}

void NaviEditor::mouseDown (const juce::MouseEvent& e)
{
    if (scareOverlay != nullptr)
        return;
    // Interactive Win98 Menu Bar at y in [26..44]
    if (e.y >= 26 && e.y <= 45)
    {
        if (e.x >= 10 && e.x < 56)       { modelList.stepModel (+1); }
        else if (e.x >= 56 && e.x < 96)  { crt.toggleFreqCurve(); }
        else if (e.x >= 96 && e.x < 138) { toggleAbout(); }
    }
}

void NaviEditor::timerCallback()
{
    if (scareOverlay != nullptr)
    {
        if (juce::Time::getMillisecondCounterHiRes() - scareStartMs >= 3000.0)
            scareOverlay.reset();
        else
            scareOverlay->tick();
    }
    crt.tick();
    repaint (0, getHeight() - 24, getWidth(), 24);
}

void NaviEditor::resized()
{
    auto b = getLocalBounds();

    // Title bar buttons
    closeTitleBtn.setBounds (b.getRight() - 22, 6, 16, 14);
    helpTitleBtn.setBounds  (b.getRight() - 40, 6, 16, 14);

    // CRT Viewport
    crt.setBounds (10, 48, b.getWidth() - 20, 148);

    // Lower control area: Left = Model, Right = Mix + Noise (Noise / Click / Crackle)
    const int topY = 204;
    const int leftW = 204;
    modelList.setBounds (18, topY + 18, leftW - 16, 136);
    prevBtn.setBounds   (18, topY + 159, (leftW - 22) / 2, 21);
    nextBtn.setBounds   (18 + (leftW - 22) / 2 + 6, topY + 159, (leftW - 22) / 2, 21);

    const int rightX = 10 + leftW + 10;
    const int rightW = b.getWidth() - rightX - 10;
    mixSlider.setBounds     (rightX + 10, topY + 18, rightW - 20, 32);
    noiseSlider.setBounds   (rightX + 10, topY + 80, rightW - 20, 31);
    clickSlider.setBounds   (rightX + 10, topY + 113, rightW - 20, 31);
    crackleSlider.setBounds (rightX + 10, topY + 146, rightW - 20, 31);

    if (aboutDlg != nullptr)
        aboutDlg->setBounds (b.withSizeKeepingCentre (356, 192));
    if (scareOverlay != nullptr)
        scareOverlay->setBounds (b);
}

void NaviEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds();
    g.setColour (navi::w98::face);
    g.fillRect (b);
    navi::w98::drawBevelRaised (g, b, false);

    // ---- Title bar ---------------------------------------------------------
    auto tb = b.reduced (3).withHeight (20);
    g.setGradientFill (juce::ColourGradient (navi::w98::titleL, (float) tb.getX(), 0.0f,
                                             navi::w98::titleR, (float) tb.getRight(), 0.0f, false));
    g.fillRect (tb);
    if (iconImg.isValid())
        g.drawImageWithin (iconImg, tb.getX() + 3, tb.getY() + 2, 16, 16, juce::RectanglePlacement::centred);
    g.setFont (navi::w98::uiFont (11.5f, true));
    g.setColour (navi::w98::titleText);
    g.drawText ("NAVI.EXE - [Wired Audio Terminal]", tb.withTrimmedLeft (24).withTrimmedRight (44),
                juce::Justification::centredLeft, false);

    // ---- Menu bar ----------------------------------------------------------
    const int my = 26;
    g.setFont (navi::w98::uiFont (11.5f, false));
    g.setColour (navi::w98::textCol);
    g.drawText ("Device", 12, my, 44, 18, juce::Justification::centredLeft, false);
    g.drawText ("View",   58, my, 38, 18, juce::Justification::centredLeft, false);
    g.drawText ("Help",   98, my, 38, 18, juce::Justification::centredLeft, false);
    g.setColour (navi::w98::shadow);
    g.fillRect (4, my + 18, b.getWidth() - 8, 1);
    g.setColour (navi::w98::highlight);
    g.fillRect (4, my + 19, b.getWidth() - 8, 1);

    // ---- GroupBoxes --------------------------------------------------------
    const int topY = 204;
    const int leftW = 204;
    navi::w98::drawGroupBox (g, { 10, topY, leftW, 188 }, "Model");

    const int rightX = 10 + leftW + 10;
    const int rightW = b.getWidth() - rightX - 10;
    navi::w98::drawGroupBox (g, { rightX, topY, rightW, 56 }, "Mix");
    navi::w98::drawGroupBox (g, { rightX, topY + 62, rightW, 126 }, "Noise (Noise / Click / Crackle)");

    // ---- Status bar --------------------------------------------------------
    const int sy = b.getHeight() - 22;
    const auto params = proc.readParams();
    const int mIdx = std::clamp (params.model, 0, navi::numModels - 1);

    juce::Rectangle<int> p1 (6, sy, 184, 17);
    juce::Rectangle<int> p2 (193, sy, 152, 17);
    juce::Rectangle<int> p3 (348, sy, b.getWidth() - 354, 17);
    navi::w98::drawThinSunken (g, p1);
    navi::w98::drawThinSunken (g, p2);
    navi::w98::drawThinSunken (g, p3);

    g.setFont (navi::w98::uiFont (11.0f, false));
    g.setColour (navi::w98::textCol);
    g.drawText (crt.isShowingFreq() ? "STATUS: CONNECTED (EQ+OSC)" : "STATUS: CONNECTED (OSC)",
                p1.reduced (5, 0), juce::Justification::centredLeft, false);
    g.drawText (juce::String ("MODEL: ") + navi::models[(size_t) mIdx].name,
                p2.reduced (5, 0), juce::Justification::centredLeft, false);
    g.drawText (juce::String (proc.getSampleRateHz() * 0.001, 1) + " kHz | 2x ADAA",
                p3.reduced (5, 0), juce::Justification::centredLeft, false);

    // Win98 bottom-right resize grip dots
    for (int d = 0; d < 3; ++d)
    {
        const int ox = b.getRight() - 5 - d * 3;
        const int oy = b.getBottom() - 5;
        g.setColour (navi::w98::highlight);
        g.fillRect (ox, oy - d * 3, 1, 1);
        g.setColour (navi::w98::shadow);
        g.fillRect (ox - 1, oy - d * 3 - 1, 1, 1);
    }
}
