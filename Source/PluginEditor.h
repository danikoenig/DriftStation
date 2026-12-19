#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "FrameOverlay.h"
#include "Look.h"
#include "Knob.h"
#include "Widgets.h"

// Die eigentliche Oberflaeche in fester Groesse (1000 x 516). Der Editor skaliert sie.
class DriftPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseW = 1000, baseH = 516;
    explicit DriftPanel (DriftStationProcessor&);
    ~DriftPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void pollNow() { timerCallback(); memoryView.refresh(); }

private:
    void timerCallback() override;
    void applyTheme (int index);
    void refreshColours();
    void showMenu();
    void setupToggle (juce::ToggleButton& b, const juce::String& text, juce::Colour c,
                      const juce::String& paramID, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att,
                      const juce::String& tip);

    DriftStationProcessor& processor;
    DriftLookAndFeel lnf;

    AlgoSelector algoSelector;
    MemoryView memoryView;
    LevelBar inBar { "IN" }, loopBar { "LOOP" };

    Knob kIn, kBlur, kDrift, kTranspose, kSupcom, kFb, kMix, kLimit;

    SegmentSwitch hpfSwitch, lpfSwitch, recSwitch, gateSwitch;
    juce::ToggleButton reverseButton, monoButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> reverseAtt, monoAtt;
    TempoFader tempoFader;
    SegmentSwitch tempoRangeSwitch;
    MomentaryButton eraseButton;
    ActionButton clearButton { "CLEAR ALL", DriftColours::clip };
    MenuButton menuButton;
    int themeIdx = -1;

    juce::Rectangle<int> knobCard, bottomCard, tempoCard;
    juce::Rectangle<int> hpfLabel, lpfLabel, recLabel, gateLabel;

    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DriftPanel)
};

// Plugin-Fenster: frei skalierbar (Seitenverhaeltnis fest), Groesse wird im Projekt gespeichert
class DriftStationEditor : public juce::AudioProcessorEditor
{
    FrameOverlay frameOverlay;

public:
    explicit DriftStationEditor (DriftStationProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void pollNow() { panel.pollNow(); }

private:
    DriftStationProcessor& proc;
    DriftPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DriftStationEditor)
};
