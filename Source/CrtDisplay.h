#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <BinaryData.h>
#include "Win98Theme.h"
#include "PluginProcessor.h"

namespace navi
{
class CrtDisplay final : public juce::Component
{
public:
    explicit CrtDisplay (NaviProcessor& p) : proc (p) {}

    void toggleFreqCurve() { showFreq = ! showFreq; repaint(); }
    bool isShowingFreq() const noexcept { return showFreq; }

    void tick()
    {
        const unsigned h = proc.scope.head.load (std::memory_order_acquire);
        const int n = std::min ((int) (h - lastHead), ScopeFeed::size);
        for (int i = 0; i < n; ++i)
        {
            const float s = proc.scope.w[(lastHead + (unsigned) i) & (ScopeFeed::size - 1)].load (std::memory_order_relaxed);
            ring[(size_t) wp] = s;
            wp = (wp + 1) & (kScope - 1);
        }
        lastHead = h;
        const float pOut = proc.scope.peakOut.exchange (0.0f, std::memory_order_relaxed);
        levelSmooth = std::max (pOut, levelSmooth * 0.86f);
        ++frameCount;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        w98::drawBevelSunken (g, b);
        auto scr = b.reduced (2);

        g.saveState();
        g.reduceClipRegion (scr);
        g.setColour (juce::Colour (0xff020302));
        g.fillRect (scr);

        const auto params = proc.readParams();
        const int mIdx = std::clamp (params.model, 0, numModels - 1);
        const auto& model = models[(size_t) mIdx];

        // Animated lo-fi static grain on pure black CRT
        {
            uint32_t s = (uint32_t) (frameCount * 2654435761u + 97u);
            const int baseDots = 180 + (int) ((params.noise + params.click + params.crackle) * 140.0f);
            for (int i = 0; i < baseDots; ++i)
            {
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                const int gx = scr.getX() + (int) (s % (uint32_t) std::max (1, scr.getWidth()));
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                const int gy = scr.getY() + (int) (s % (uint32_t) std::max (1, scr.getHeight()));
                const uint8_t v = (uint8_t) (18 + (s & 0x2f));
                g.setColour (juce::Colour (0x55000000 | (v << 16) | (v << 8) | v));
                g.fillRect (gx, gy, (s & 4) ? 2 : 1, 1);
            }
        }

        // Subtle Sound-Recorder green grid
        g.setColour (juce::Colour (0x2400ff44));
        const int midY = scr.getCentreY();
        g.drawHorizontalLine (midY, (float) scr.getX(), (float) scr.getRight());
        for (int x = scr.getX() + 24; x < scr.getRight(); x += 24)
            g.drawVerticalLine (x, (float) scr.getY(), (float) scr.getBottom());

        // Optional static frequency response curve (cyan)
        if (showFreq)
        {
            const auto t = computeTargets (params, proc.getSampleRateHz());
            juce::Path eq;
            const int w = scr.getWidth();
            for (int px = 0; px <= w; px += 2)
            {
                const double norm = (double) px / (double) std::max (1, w);
                const double freq = 40.0 * std::pow (300.0, norm); // 40 Hz .. 12 kHz
                const double db = std::clamp (responseDb (t, proc.getSampleRateHz(), freq), -36.0, 12.0);
                const float y = (float) scr.getBottom() - (float) ((db + 36.0) / 48.0) * (float) (scr.getHeight() - 14) - 6.0f;
                if (px == 0) eq.startNewSubPath ((float) (scr.getX() + px), y);
                else         eq.lineTo ((float) (scr.getX() + px), y);
            }
            g.setColour (w98::crtCyan.withAlpha (0.55f));
            g.strokePath (eq, juce::PathStrokeType (1.25f));
        }

        // Win98 Sound Recorder phosphor green oscilloscope waveform
        {
            juce::Path wave;
            const int w = scr.getWidth();
            const float amp = (float) scr.getHeight() * 0.36f;
            for (int px = 0; px < w; ++px)
            {
                const int idx = (wp - w + px) & (kScope - 1);
                const float s = std::clamp (ring[(size_t) idx], -1.0f, 1.0f);
                const float y = (float) midY - s * amp;
                if (px == 0) wave.startNewSubPath ((float) scr.getX(), y);
                else         wave.lineTo ((float) (scr.getX() + px), y);
            }
            g.setColour (w98::crtGreen.withAlpha (0.28f));
            g.strokePath (wave, juce::PathStrokeType (3.0f));
            g.setColour (w98::crtGreen);
            g.strokePath (wave, juce::PathStrokeType (1.3f));
        }

        // CRT horizontal scanlines + subtle noise grain synced to crackle/click
        g.setColour (juce::Colour (0x2c000000));
        for (int y = scr.getY(); y < scr.getBottom(); y += 2)
            g.fillRect (scr.getX(), y, scr.getWidth(), 1);

        if (params.noise > 0.05f || params.click > 0.05f || params.crackle > 0.05f)
        {
            uint32_t s = (uint32_t) (frameCount * 2654435761u + 17u);
            const int specks = (int) ((params.noise + params.click + params.crackle) * 8.0f);
            g.setColour (juce::Colour (0x38ffffff));
            for (int i = 0; i < specks; ++i)
            {
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                const int gx = scr.getX() + (int) (s % (uint32_t) std::max (1, scr.getWidth()));
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                const int gy = scr.getY() + (int) (s % (uint32_t) std::max (1, scr.getHeight()));
                g.fillRect (gx, gy, 2, 1);
            }
        }

        // HUD text
        g.setFont (w98::monoFont (12.0f));
        g.setColour (w98::crtCyan);
        g.drawText (juce::String ("LAYER: ") + model.name + "  [" + juce::String::fromUTF8 (model.kana) + "]",
                    scr.getX() + 7, scr.getY() + 4, scr.getWidth() - 14, 15, juce::Justification::left, false);

        g.setFont (w98::monoFont (10.5f));
        g.setColour (juce::Colour (0xb0b8f0ff));
        g.drawText (model.info, scr.getX() + 7, scr.getY() + 19, scr.getWidth() - 14, 13, juce::Justification::left, false);

        // Bottom-left telemetry
        const juce::String tel = "MIX " + juce::String (juce::roundToInt (params.mix * 100.0f))
                               + "%  NSE " + juce::String (juce::roundToInt (params.noise * 100.0f))
                               + "%  CLK " + juce::String (juce::roundToInt (params.click * 100.0f))
                               + "%  CRK " + juce::String (juce::roundToInt (params.crackle * 100.0f)) + "%";
        g.setColour (w98::crtGreen.withAlpha (0.85f));
        g.drawText (tel, scr.getX() + 7, scr.getBottom() - 17, 320, 14, juce::Justification::left, false);

        // Classic 1998 digicam timestamp
        g.setFont (w98::monoFont (12.0f));
        g.setColour (w98::crtAmber);
        g.drawText ("1998/07/06", scr.getRight() - 88, scr.getBottom() - 18, 82, 15, juce::Justification::right, false);

        g.restoreState();
    }

private:
    static constexpr int kScope = 512;
    NaviProcessor& proc;
    std::array<float, kScope> ring {};
    int wp = 0;
    unsigned lastHead = 0;
    float levelSmooth = 0.0f;
    uint32_t frameCount = 0;
    bool showFreq = true;
};
} // namespace navi
