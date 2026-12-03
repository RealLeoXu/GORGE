#pragma once
// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include <JuceHeader.h>
#include <vector>
#include "CustomAudioProcessor.h"
#include "components/DualRingKnob.h"
#include "components/ModPill.h"
#include "components/VizView.h"

class GORGEAudioEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit GORGEAudioEditor(GORGEAudioProcessor&);
    ~GORGEAudioEditor() override;

    void paint(juce::Graphics&) override;
    // drag ghost goes here so it's drawn above the children
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    // click the logo to toggle theme
    void mouseDown(const juce::MouseEvent&) override;

private:
    // 30Hz resync for automation / preset recall / undo
    void timerCallback() override;

    GORGEAudioProcessor& processorRef;

    std::unique_ptr<DualRingKnob> knobs[8];

    // cached, findParam() is a linear search
    juce::RangedAudioParameter* knobInnerParams[8] {};
    juce::RangedAudioParameter* knobOuterParams[8] {};

    struct IoSlider {
        juce::Label  label;
        juce::Slider slider;
    };
    static constexpr int kNumIoParams = 7;
    IoSlider                    ioSliders[kNumIoParams];
    juce::RangedAudioParameter* ioParams[kNumIoParams] {};

    // === Mod Pills ===
    static constexpr int kNumPills = 5;
    std::unique_ptr<ModPill> pills[kNumPills];

    VizView vizView;

    // Drag state (updated by pill callbacks)
    int                modDragSource = -1;  // 1-5 while dragging, -1 = idle
    juce::Point<float> modDragScreenPos;

    // Per-knob active mod assignment tracking
    struct KnobMod {
        int slotN  = -1;  // RNBO slot number (1-16), -1 = unassigned
        int srcIdx = -1;  // source index (1-5), -1 = unassigned
    };
    KnobMod knobModInner[8];
    KnobMod knobModOuter[8];

    // SLOT_SRC/DEPTH/DEST 1-16, cached
    juce::RangedAudioParameter* slotSrcParams[16] {};
    juce::RangedAudioParameter* slotDepthParams[16] {};
    juce::RangedAudioParameter* slotDestParams[16] {};

    // Mod system methods
    void onModDragStarted(int src, juce::Point<float> screenPos);
    void onModDragMoved(juce::Point<float> screenPos);
    void onModDragEnded(juce::Point<float> screenPos);
    void assignOrToggleMod(int knobIdx, bool isInner, int srcIdx);
    void onSourceDepthChanged(int srcIdx, float depth);
    void updateKnobModVisuals();
    void restoreModStateFromParams();

    // Each mod slot has its own depth. The selected ring is the one the
    // pill slider edits; -1 = nothing selected, slider sets the depth for
    // the next drag.
    int  selectedKnobIdx = -1;
    bool selectedIsInner = false;
    void selectSlot(int knobIdx, bool isInner);
    void clearSelection();

    // Hit-test a screen position against knob rings
    struct HitResult { int knobIdx = -1; bool isInner = false; bool valid = false; };
    HitResult hitTestKnob(juce::Point<float> screenPos) const;

    // RNBO slot helpers
    int  findEmptySlot() const;
    void setSlotParams(int slotN, int srcIdx, int destVal, float depth);
    void clearSlotParams(int slotN);

    // === Presets ===
    // One JSON file per preset (same format as get/setStateInformation).
    // RNBO's built-in presets.json can't be written at runtime.
    std::vector<juce::File> presetFiles;   // sorted by name
    int          currentPresetIdx  = -1;   // index into presetFiles; -1 = INIT / unsaved
    juce::String currentPresetName { "INIT" };

    juce::TextButton presetPrevBtn { "<" }, presetNextBtn { ">" };
    juce::TextButton presetNameBtn;
    juce::TextButton saveBtn { "SAVE" }, initBtn { "INIT" };

    void refreshPresetList();
    void loadPresetAt(int idx);
    void showPresetMenu();
    void promptSaveNewPreset();
    void doInit();
    void syncIoSlidersFromParams();

    // colours for sliders/buttons that use setColour()
    void applyTheme();

    // Archivo font for the buttons
    std::unique_ptr<juce::LookAndFeel_V4> buttonLnf;

    static constexpr int kWidth  = 820;
    static constexpr int kHeight = 560;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GORGEAudioEditor)
};
