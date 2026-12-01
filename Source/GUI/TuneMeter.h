#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/** Central tuning meter: needle shows cents from the target note, plus note name, Hz and applied correction. */
class TuneMeter : public juce::Component
{
public:
    void setState (float hz, float midi, int target, float correctionCents, bool voiced, bool active);
    void paint (juce::Graphics&) override;

private:
    static juce::String noteName (int midi);

    float hz = 0.0f, midi = 0.0f, needle = 0.0f, correction = 0.0f;
    int target = -1;
    bool voiced = false, active = true;
};
