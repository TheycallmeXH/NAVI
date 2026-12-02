#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Models.h"

namespace navi
{
namespace pid
{
    inline constexpr const char* model   = "model";
    inline constexpr const char* mix     = "mix";
    inline constexpr const char* noise   = "noise";
    inline constexpr const char* click   = "click";
    inline constexpr const char* crackle = "crackle";
}

inline juce::StringArray modelNames()
{
    juce::StringArray s;
    for (const auto& m : models) s.add (m.name);
    return s;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using Attr = AudioParameterFloatAttributes;
    AudioProcessorValueTreeState::ParameterLayout layout;

    const auto percent = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f, 0.0f), def,
            Attr().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
                  .withValueFromStringFunction ([] (const String& s) { return s.retainCharacters ("0123456789.").getFloatValue() * 0.01f; }));
    };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::model, 1 }, "Model", modelNames(), defaultModelIndex));
    layout.add (percent (pid::mix,     "Mix",     1.0f));
    layout.add (percent (pid::noise,   "Noise",   0.35f));
    layout.add (percent (pid::click,   "Click",   0.35f));
    layout.add (percent (pid::crackle, "Crackle", 0.35f));
    return layout;
}
} // namespace navi
