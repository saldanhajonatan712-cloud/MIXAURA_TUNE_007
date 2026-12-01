#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamIDs
{
inline constexpr const char* bypass   = "bypass";
inline constexpr const char* key      = "key";
inline constexpr const char* scale    = "scale";
inline constexpr const char* retune   = "retuneSpeed";
inline constexpr const char* humanize = "humanize";
inline constexpr const char* flexTune = "flexTune";
inline constexpr const char* a4       = "a4";
inline juce::String note (int pc) { return "note" + juce::String (pc); }
} // namespace ParamIDs

inline const juce::StringArray& noteNames()
{
    static const juce::StringArray n { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n;
}

inline const juce::StringArray& scaleNames()
{
    static const juce::StringArray s { "Chromatic", "Major", "Minor", "Harmonic Minor",
                                       "Major Pentatonic", "Minor Pentatonic", "Blues", "Custom" };
    return s;
}

constexpr int kManualScaleIndex = 7;

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::bypass, 1 }, "Bypass", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::key, 1 }, "Key", noteNames(), 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::scale, 1 }, "Scale", scaleNames(), 1));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::retune, 1 }, "Retune Speed", NormalisableRange<float> (0.0f, 400.0f, 0.1f, 0.45f), 30.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 0) + " ms"; })));

    auto percent = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v * 100.0f, 0) + " %"; });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::humanize, 1 }, "Humanize",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::flexTune, 1 }, "Flex-Tune",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::a4, 1 }, "A4 Reference", NormalisableRange<float> (420.0f, 460.0f, 0.1f), 440.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " Hz"; })));

    for (int i = 0; i < 12; ++i)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::note (i), 1 }, "Note " + noteNames()[i], true));
    return layout;
}
