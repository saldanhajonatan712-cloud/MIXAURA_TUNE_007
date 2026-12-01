#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/AuraLookAndFeel.h"
#include "GUI/TuneMeter.h"
#include "GUI/VirtualKeyboard.h"
#include "GUI/LevelMeter.h"

class AutoTune007Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AutoTune007Editor (AutoTune007Processor&);
    ~AutoTune007Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& title);
    void setupLabel (juce::Label&, const juce::String& text);
    void setParam (const juce::String& id, float plainValue);
    void onKeyboardNote (int pc);
    void onDetectKey();

    AutoTune007Processor& proc;
    AuraLookAndFeel lnf;

    juce::TextButton bypassButton { "BYPASS" }, detectKeyButton { "DETECTAR TOM" };
    juce::ComboBox keyBox, scaleBox;
    juce::Label keyLabel, scaleLabel, notesLabel;
    juce::Slider retuneKnob, humanizeKnob, flexKnob, a4Knob;
    juce::Label retuneLabel, humanizeLabel, flexLabel, a4Label;
    TuneMeter meter;
    VirtualKeyboard keyboard;
    LevelMeter inMeter { "IN" }, outMeter { "OUT" };

    bool listening = false;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAtt> retuneAtt, humanizeAtt, flexAtt, a4Att;
    std::unique_ptr<ButtonAtt> bypassAtt;
    std::unique_ptr<ComboAtt> keyAtt, scaleAtt;

    juce::Rectangle<float> leftPanel, centrePanel, rightPanel, bottomPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoTune007Editor)
};
