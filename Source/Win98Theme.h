#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>

namespace navi::w98
{
inline const juce::Colour face          { 0xffc0c0c0 };
inline const juce::Colour highlight     { 0xffffffff };
inline const juce::Colour light         { 0xffdfdfdf };
inline const juce::Colour shadow        { 0xff808080 };
inline const juce::Colour darkShadow    { 0xff000000 };
inline const juce::Colour titleL        { 0xff000080 };
inline const juce::Colour titleR        { 0xff1084d0 };
inline const juce::Colour titleText     { 0xffffffff };
inline const juce::Colour textCol       { 0xff000000 };
inline const juce::Colour textDisabled  { 0xff808080 };
inline const juce::Colour windowBg      { 0xffffffff };
inline const juce::Colour selBg         { 0xff000080 };
inline const juce::Colour selText       { 0xffffffff };
inline const juce::Colour crtBg         { 0xff040c10 };
inline const juce::Colour crtGreen      { 0xff00ff38 };
inline const juce::Colour crtCyan       { 0xff5ce1e6 };
inline const juce::Colour crtAmber      { 0xffff9a24 };

inline juce::Font uiFont (float h = 12.0f, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Tahoma", h, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font monoFont (float h = 12.0f)
{
    static juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor (
        BinaryData::ShareTechMono_ttf, BinaryData::ShareTechMono_ttfSize);
    return juce::Font (juce::FontOptions (tf).withHeight (h));
}

inline void drawBevelRaised (juce::Graphics& g, juce::Rectangle<int> r, bool pressed = false)
{
    if (r.getWidth() < 4 || r.getHeight() < 4) return;
    const auto tlOut = pressed ? darkShadow : highlight;
    const auto tlIn  = pressed ? shadow     : light;
    const auto brOut = pressed ? highlight  : darkShadow;
    const auto brIn  = pressed ? light      : shadow;

    // outer
    g.setColour (tlOut);
    g.fillRect (r.getX(), r.getY(), r.getWidth() - 1, 1);
    g.fillRect (r.getX(), r.getY(), 1, r.getHeight() - 1);
    g.setColour (brOut);
    g.fillRect (r.getX(), r.getBottom() - 1, r.getWidth(), 1);
    g.fillRect (r.getRight() - 1, r.getY(), 1, r.getHeight());

    // inner
    auto ri = r.reduced (1);
    g.setColour (tlIn);
    g.fillRect (ri.getX(), ri.getY(), ri.getWidth() - 1, 1);
    g.fillRect (ri.getX(), ri.getY(), 1, ri.getHeight() - 1);
    g.setColour (brIn);
    g.fillRect (ri.getX(), ri.getBottom() - 1, ri.getWidth(), 1);
    g.fillRect (ri.getRight() - 1, ri.getY(), 1, ri.getHeight());
}

inline void drawBevelSunken (juce::Graphics& g, juce::Rectangle<int> r)
{
    if (r.getWidth() < 4 || r.getHeight() < 4) return;
    g.setColour (shadow);
    g.fillRect (r.getX(), r.getY(), r.getWidth() - 1, 1);
    g.fillRect (r.getX(), r.getY(), 1, r.getHeight() - 1);
    g.setColour (highlight);
    g.fillRect (r.getX(), r.getBottom() - 1, r.getWidth(), 1);
    g.fillRect (r.getRight() - 1, r.getY(), 1, r.getHeight());

    auto ri = r.reduced (1);
    g.setColour (darkShadow);
    g.fillRect (ri.getX(), ri.getY(), ri.getWidth() - 1, 1);
    g.fillRect (ri.getX(), ri.getY(), 1, ri.getHeight() - 1);
    g.setColour (light);
    g.fillRect (ri.getX(), ri.getBottom() - 1, ri.getWidth(), 1);
    g.fillRect (ri.getRight() - 1, ri.getY(), 1, ri.getHeight());
}

inline void drawThinSunken (juce::Graphics& g, juce::Rectangle<int> r)
{
    g.setColour (shadow);
    g.fillRect (r.getX(), r.getY(), r.getWidth() - 1, 1);
    g.fillRect (r.getX(), r.getY(), 1, r.getHeight() - 1);
    g.setColour (highlight);
    g.fillRect (r.getX(), r.getBottom() - 1, r.getWidth(), 1);
    g.fillRect (r.getRight() - 1, r.getY(), 1, r.getHeight());
}

inline void drawGroupBox (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    auto box = r.withTrimmedTop (6);
    g.setColour (highlight);
    g.drawRect (box.translated (1, 1), 1);
    g.setColour (shadow);
    g.drawRect (box, 1);

    auto f = uiFont (12.0f, false);
    g.setFont (f);
    const int tw = (int) std::ceil (f.getStringWidthFloat (title)) + 8;
    juce::Rectangle<int> lbl (r.getX() + 8, r.getY(), tw, 14);
    g.setColour (face);
    g.fillRect (lbl);
    g.setColour (textCol);
    g.drawText (title, lbl, juce::Justification::centred, false);
}

inline void drawDitherRect (juce::Graphics& g, juce::Rectangle<int> r)
{
    g.setColour (light);
    g.fillRect (r);
    g.setColour (face);
    for (int y = r.getY(); y < r.getBottom(); ++y)
        for (int x = r.getX() + (y & 1); x < r.getRight(); x += 2)
            g.fillRect (x, y, 1, 1);
}
} // namespace navi::w98
