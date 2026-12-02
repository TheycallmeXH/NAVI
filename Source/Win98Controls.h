#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Win98Theme.h"
#include "Models.h"

namespace navi
{
class Win98Button final : public juce::Button
{
public:
    explicit Win98Button (const juce::String& label) : juce::Button (label) {}

    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        auto b = getLocalBounds();
        g.setColour (w98::face);
        g.fillRect (b);
        w98::drawBevelRaised (g, b, down);
        g.setFont (w98::uiFont (11.5f, false));
        g.setColour (w98::textCol);
        g.drawText (getButtonText(), b.translated (down ? 1 : 0, down ? 1 : 0), juce::Justification::centred, false);
    }
};

/*  Authentic Win98 horizontal trackbar with sunken groove, tick marks, 3D raised thumb, and sunken readout. */
class Win98SliderRow final : public juce::Component
{
public:
    Win98SliderRow (juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& labelText)
        : label (labelText)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        slider.setLookAndFeel (&lnf);
        addAndMakeVisible (slider);
        attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
        slider.onValueChange = [this] { repaint(); };
    }

    ~Win98SliderRow() override { slider.setLookAndFeel (nullptr); }

    void resized() override
    {
        auto b = getLocalBounds();
        slider.setBounds (b.withTrimmedLeft (86).withTrimmedRight (52));
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds();
        g.setFont (w98::uiFont (11.5f, false));
        g.setColour (w98::textCol);
        g.drawText (label, b.withWidth (84), juce::Justification::centredLeft, false);

        // Tick marks under trackbar
        const int tx0 = 92, tx1 = b.getWidth() - 58;
        const int ty = b.getBottom() - 5;
        g.setColour (w98::shadow);
        for (int i = 0; i <= 8; ++i)
        {
            const int x = tx0 + (tx1 - tx0) * i / 8;
            g.fillRect (x, ty, 1, (i % 4 == 0) ? 4 : 2);
        }

        // Sunken value readout box
        juce::Rectangle<int> box (b.getRight() - 46, b.getCentreY() - 10, 46, 20);
        g.setColour (w98::windowBg);
        g.fillRect (box);
        w98::drawBevelSunken (g, box);
        g.setFont (w98::uiFont (11.0f, false));
        g.setColour (w98::textCol);
        const int pct = juce::roundToInt (slider.getValue() * 100.0);
        g.drawText (juce::String (pct) + "%", box, juce::Justification::centred, false);
    }

private:
    struct Lnf final : juce::LookAndFeel_V4
    {
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                               float sliderPos, float, float,
                               juce::Slider::SliderStyle, juce::Slider&) override
        {
            const int cy = y + h / 2 - 2;
            juce::Rectangle<int> groove (x + 4, cy - 2, w - 8, 4);
            g.setColour (w98::face);
            g.fillRect (groove);
            w98::drawBevelSunken (g, groove);

            const int tw = 11, th = 20;
            juce::Rectangle<int> thumb ((int) std::round (sliderPos) - tw / 2, cy - th / 2, tw, th);
            g.setColour (w98::face);
            g.fillRect (thumb);
            w98::drawBevelRaised (g, thumb, false);
        }
    };

    Lnf lnf;
    juce::String label;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
};

/*  Authentic Win98 sunken ListBox for selecting the 12 device models. */
class Win98ModelList final : public juce::Component,
                             private juce::ListBoxModel
{
public:
    explicit Win98ModelList (juce::AudioProcessorValueTreeState& state)
        : apvts (state)
    {
        list.setModel (this);
        list.setRowHeight (17);
        list.setColour (juce::ListBox::backgroundColourId, w98::windowBg);
        list.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        list.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, w98::face);
        list.getVerticalScrollBar().setColour (juce::ScrollBar::trackColourId, w98::light);
        addAndMakeVisible (list);

        if (auto* p = apvts.getParameter (pid::model))
        {
            const int idx = juce::roundToInt (p->convertFrom0to1 (p->getValue()));
            list.selectRow (idx, false, true);
        }
        apvts.addParameterListener (pid::model, &listener);
        listener.onChanged = [this] (float v)
        {
            const int idx = juce::roundToInt (v);
            juce::MessageManager::callAsync ([this, idx]
            {
                if (list.getSelectedRow() != idx)
                    list.selectRow (idx, false, true);
            });
        };
    }

    ~Win98ModelList() override
    {
        apvts.removeParameterListener (pid::model, &listener);
    }

    void resized() override
    {
        list.setBounds (getLocalBounds().reduced (2));
        if (list.getSelectedRow() >= 0)
            list.scrollToEnsureRowIsOnscreen (list.getSelectedRow());
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (w98::windowBg);
        g.fillRect (getLocalBounds());
        w98::drawBevelSunken (g, getLocalBounds());
    }

    int getNumRows() override { return numModels; }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (row < 0 || row >= numModels) return;
        if (selected)
        {
            g.setColour (w98::selBg);
            g.fillRect (0, 0, w, h);
            g.setColour (w98::selText);
        }
        else
        {
            g.setColour (w98::textCol);
        }
        g.setFont (w98::uiFont (11.5f, selected));
        g.drawText (models[(size_t) row].name, 5, 0, w - 42, h, juce::Justification::centredLeft, false);
        g.setFont (w98::uiFont (10.5f, false));
        g.drawText (juce::String::fromUTF8 (models[(size_t) row].kana), w - 42, 0, 38, h, juce::Justification::centredRight, false);
    }

    void selectedRowsChanged (int lastRowSelected) override
    {
        if (lastRowSelected < 0 || lastRowSelected >= numModels) return;
        if (auto* p = apvts.getParameter (pid::model))
        {
            const float norm = p->convertTo0to1 ((float) lastRowSelected);
            if (std::abs (p->getValue() - norm) > 1.0e-4f)
                p->setValueNotifyingHost (norm);
        }
    }

    void stepModel (int delta)
    {
        const int cur = std::max (0, list.getSelectedRow());
        const int next = (cur + delta + numModels) % numModels;
        list.selectRow (next, false, true);
    }

private:
    struct ParamListener final : juce::AudioProcessorValueTreeState::Listener
    {
        std::function<void (float)> onChanged;
        void parameterChanged (const juce::String&, float newValue) override
        {
            if (onChanged) onChanged (newValue);
        }
    };

    juce::AudioProcessorValueTreeState& apvts;
    juce::ListBox list;
    ParamListener listener;
};
} // namespace navi
