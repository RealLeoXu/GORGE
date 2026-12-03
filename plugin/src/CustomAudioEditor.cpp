// GORGE - Copyright (c) 2026 Leo Xu. AGPL-3.0, see LICENSE.
#include "CustomAudioEditor.h"
#include "components/GorgeFont.h"
#include "components/GorgeTheme.h"
#include "components/GorgeCredit.h"
#include <algorithm>

namespace
{
    // dark / light colours
    juce::Colour cBg()        { return GorgeTheme::isDark.load() ? juce::Colour(0xff232220) : juce::Colour(0xffdbd8d2); }
    juce::Colour cPanel()     { return GorgeTheme::isDark.load() ? juce::Colour(0xff2a2926) : juce::Colour(0xffd3d0c9); }
    juce::Colour cPanelHi()   { return GorgeTheme::isDark.load() ? juce::Colour(0xff333230) : juce::Colour(0xffe2dfd9); }
    juce::Colour cDivider()   { return GorgeTheme::isDark.load() ? juce::Colour(0xff4a4844) : juce::Colour(0xffb9b5ac); }
    juce::Colour cInk()       { return GorgeTheme::isDark.load() ? juce::Colour(0xffe8e4dc) : juce::Colour(0xff3a3833); }
    juce::Colour cMuted()     { return GorgeTheme::isDark.load() ? juce::Colour(0xff9b968b) : juce::Colour(0xff726f68); }
    juce::Colour cIoTrack()   { return GorgeTheme::isDark.load() ? juce::Colour(0xff45433e) : juce::Colour(0xffc6c2b9); }
    juce::Colour cAccent()    { return GorgeTheme::isDark.load() ? juce::Colour(0xff6f9277) : juce::Colour(0xff5e7a64); }

    // only swaps the button font
    struct GorgeButtonLookAndFeel : public juce::LookAndFeel_V4
    {
        juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
        {
            return gorgeFont(juce::jmin(15.0f, (float)buttonHeight * 0.6f), GorgeWeight::Bold);
        }
    };

    // Knob labels in signal chain order
    const char* kKnobLabels[8] = {
        "OSC", "SYNC", "PWM", "BEND", "PD", "RM", "CRSP", "NOTCH"
    };

    constexpr int   kKnobSize      = 120;
    constexpr int   kKnobGap       = 18;
    constexpr int   kStaggerOffset = kKnobSize / 2 + kKnobGap / 2;
    constexpr int   kRightPanelW   = 140;
    constexpr int   kTopSpace      = 12;  // blank margin above the top bar
    constexpr int   kTopBarH       = 34;  // the bar itself, not counting kTopSpace
    constexpr int   kPillRowH      = 78;
    constexpr int   kVizH          = 170;
    constexpr int   kSideMargin    = 16;

    // SLOT_DEST per knob {inner, outer} = outlet of matrix~ 17 20 in the patch.
    // Must match the patch wiring:
    //   1=WT.POS 2=SYNC.RATIO 3=SYNC.MIX 4=DUTY 5=PWM.MIX 6=BENDEPTH
    //   7=BEND.MIX 8=RM.RATIO 9=RM.MIX 10=PD.DRIVE 11=PD.MIX 12=CRISPY.RANGE
    //   13=CRISPY.MIX 14=NOTCH.SPEED 15=NOTCH.MIX 16=FILTERFOLLOW 17=SUB
    // 0 = no mod
    constexpr int kKnobDest[8][2] = {
        { 0,  1},  // OSC:  Wave(no mod),   WT.POS=1
        { 3,  2},  // SYNC: SYNC.MIX=3,     SYNC.RATIO=2
        { 5,  4},  // PWM:  PWM.MIX=5,      DUTY=4
        { 7,  6},  // BEND: BEND.MIX=7,     BENDEPTH=6
        {11, 10},  // PD:   PD.MIX=11,      PD.DRIVE=10
        { 9,  8},  // RM:   RM.MIX=9,       RM.RATIO=8
        {13, 12},  // CRSP: CRISPY.MIX=13,  CRISPY.RANGE=12
        {15, 14},  // FLTR: NOTCH.MIX=15,   NOTCH.SPEED=14
    };

    // mod source colours (same S/L, different hue)
    const juce::Colour kSrcColours[5] = {
        juce::Colour(0xffa6886e),  // PITCH  - orange
        juce::Colour(0xff6e8ea6),  // AMP    - blue
        juce::Colour(0xff8e6ea6),  // BPF-L  - purple
        juce::Colour(0xff6ea6a0),  // BPF-M  - Tiffany green
        juce::Colour(0xffa66e80),  // BPF-H  - pink
    };

    const char* kSrcNames[5] = { "PITCH", "AMP", "BPF-L", "BPF-M", "BPF-H" };

    // label shown on the pill slider, {inner, outer}
    const char* kDestLabel[8][2] = {
        { "",           "OSC POS"    },  // OSC inner isn't modulatable
        { "SYNC MIX",   "SYNC RATIO" },
        { "PWM MIX",    "PWM DUTY"   },
        { "BEND MIX",   "BEND DEPTH" },
        { "PD MIX",     "PD DRIVE"   },
        { "RM MIX",     "RM RATIO"   },
        { "CRSP MIX",   "CRSP RANGE" },
        { "NOTCH MIX",  "NOTCH SPEED"},
    };
}

// inner / outer RNBO param IDs for each of the 8 knobs
static const char* kInnerParamIDs[8] = {
    "Wave", "SYNC.MIX", "PWM.MIX", "BEND.MIX",
    "PD.MIX", "RM.MIX", "CRISPY.MIX", "NOTCH.MIX"
};
static const char* kOuterParamIDs[8] = {
    "WT.POS", "SYNC.RATIO", "DUTY", "BENDEPTH",
    "PD.DRIVE", "RM.RATIO", "CRISPY.RANGE", "NOTCH.SPEED"
};

static const char* kIoParamIDs[] = {
    "IN.THRESHOLD", "OCTAVE", "VOL.MAP.INT", "FILTERFOLLOWMIX", "SUB.VOL", "MIX", "GAIN"
};
static const char* kIoLabelTexts[] = {
    "THRESH", "OCTAVE", "VMAP", "FFLW", "SUB", "MIX", "GAIN"
};

GORGEAudioEditor::GORGEAudioEditor(GORGEAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p), vizView(p)
{
    // --- Knobs ---
    for (int i = 0; i < 8; ++i)
    {
        knobs[i] = std::make_unique<DualRingKnob>(
            kKnobLabels[i], nullptr, nullptr, i == 0 ? 6 : 0);
        knobInnerParams[i] = p.findParam(kInnerParamIDs[i]);
        knobOuterParams[i] = p.findParam(kOuterParamIDs[i]);
        knobs[i]->setParams(knobInnerParams[i], knobOuterParams[i]);
        addAndMakeVisible(*knobs[i]);
    }

    // --- IO Sliders ---
    for (int i = 0; i < kNumIoParams; ++i)
    {
        auto& row = ioSliders[i];
        auto* rp  = p.findParam(kIoParamIDs[i]);
        ioParams[i] = rp;

        row.label.setText(kIoLabelTexts[i], juce::dontSendNotification);
        row.label.setJustificationType(juce::Justification::centredLeft);
        row.label.setFont(gorgeFont(18.5f, GorgeWeight::Bold));
        addAndMakeVisible(row.label);

        row.slider.setSliderStyle(juce::Slider::LinearHorizontal);
        row.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        if (rp)
        {
            auto& nr = rp->getNormalisableRange();
            row.slider.setRange(nr.start, nr.end, (double)nr.interval);
            row.slider.setValue(rp->convertFrom0to1(rp->getValue()),
                                juce::dontSendNotification);
            row.slider.onValueChange = [this, i]() {
                if (ioParams[i])
                    ioParams[i]->setValueNotifyingHost(
                        ioParams[i]->convertTo0to1((float)ioSliders[i].slider.getValue()));
            };
        }
        addAndMakeVisible(row.slider);
    }

    // --- Mod Pills ---
    for (int i = 0; i < kNumPills; ++i)
    {
        pills[i] = std::make_unique<ModPill>(kSrcNames[i], i + 1, kSrcColours[i]);

        pills[i]->onDragStarted = [this](int src, juce::Point<float> pos) {
            onModDragStarted(src, pos);
        };
        pills[i]->onDragMoved = [this](juce::Point<float> pos) {
            onModDragMoved(pos);
        };
        pills[i]->onDragEnded = [this](juce::Point<float> pos) {
            onModDragEnded(pos);
        };
        pills[i]->onDepthChanged = [this, i](float d) {
            onSourceDepthChanged(i + 1, d);
        };

        addAndMakeVisible(*pills[i]);
    }

    // Right-click any knob ring to deassign its mod
    for (int i = 0; i < 8; ++i)
    {
        knobs[i]->onRightClickRing = [this, i](bool isInner) {
            auto& m = isInner ? knobModInner[i] : knobModOuter[i];
            if (m.slotN >= 0)
            {
                clearSlotParams(m.slotN);
                m = {};
                if (selectedKnobIdx == i && selectedIsInner == isInner)
                    clearSelection();
                updateKnobModVisuals();
            }
        };

        // click a ring to edit its mod depth
        knobs[i]->onRingClicked = [this, i](bool isInner) {
            auto& m = isInner ? knobModInner[i] : knobModOuter[i];
            if (m.slotN < 0)
                clearSelection();
            else if (selectedKnobIdx == i && selectedIsInner == isInner)
                clearSelection();
            else
                selectSlot(i, isInner);
        };
    }

    addAndMakeVisible(vizView);

    for (int s = 0; s < 16; ++s)
    {
        auto n = juce::String(s + 1);
        slotSrcParams[s]   = p.findParam("SLOT_SRC"   + n);
        slotDepthParams[s] = p.findParam("SLOT_DEPTH" + n);
        slotDestParams[s]  = p.findParam("SLOT_DEST"  + n);
    }

    // --- Preset bar (prev / name-dropdown / next / save / init) ---
    presetPrevBtn.onClick = [this] {
        if (presetFiles.empty()) return;
        int idx = currentPresetIdx <= 0 ? (int)presetFiles.size() - 1 : currentPresetIdx - 1;
        loadPresetAt(idx);
    };
    presetNextBtn.onClick = [this] {
        if (presetFiles.empty()) return;
        int idx = currentPresetIdx < 0 ? 0 : (currentPresetIdx + 1) % (int)presetFiles.size();
        loadPresetAt(idx);
    };
    presetNameBtn.onClick = [this] { showPresetMenu(); };
    saveBtn.onClick       = [this] { promptSaveNewPreset(); };
    initBtn.onClick       = [this] { doInit(); };

    buttonLnf = std::make_unique<GorgeButtonLookAndFeel>();
    for (auto* b : { &presetPrevBtn, &presetNextBtn, &presetNameBtn, &saveBtn, &initBtn })
    {
        b->setColour(juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        b->setLookAndFeel(buttonLnf.get());
        addAndMakeVisible(*b);
    }
    presetNameBtn.setButtonText(currentPresetName);
    refreshPresetList();
    applyTheme();

    setSize(kWidth, kHeight);

    // after setSize, knob geometry needs to exist
    restoreModStateFromParams();

    startTimerHz(30);
}

GORGEAudioEditor::~GORGEAudioEditor()
{
    stopTimer();

    for (auto* b : { &presetPrevBtn, &presetNextBtn, &presetNameBtn, &saveBtn, &initBtn })
        b->setLookAndFeel(nullptr);
}

// click the GORGE logo -> light/dark
void GORGEAudioEditor::mouseDown(const juce::MouseEvent& e)
{
    const juce::Rectangle<int> wordmarkHit(16, kTopSpace, 170, kTopBarH);
    if (wordmarkHit.contains(e.getPosition()))
    {
        GorgeTheme::isDark = !GorgeTheme::isDark.load();
        applyTheme();
    }
}

void GORGEAudioEditor::applyTheme()
{
    for (auto& row : ioSliders)
    {
        row.label.setColour(juce::Label::textColourId, cMuted());
        row.slider.setColour(juce::Slider::backgroundColourId, cIoTrack());
        row.slider.setColour(juce::Slider::trackColourId, cAccent());
        row.slider.setColour(juce::Slider::thumbColourId, cAccent());
    }
    for (auto* b : { &presetPrevBtn, &presetNextBtn, &presetNameBtn, &saveBtn, &initBtn })
    {
        b->setColour(juce::TextButton::buttonColourId, cPanel());
        b->setColour(juce::TextButton::buttonOnColourId, cIoTrack());
        b->setColour(juce::TextButton::textColourOffId, cInk());
    }
    repaint();
}

// keeps the UI in sync when params change from outside (automation etc.)
void GORGEAudioEditor::timerCallback()
{
    restoreModStateFromParams();
    syncIoSlidersFromParams();

    for (auto& k : knobs)
        if (k) k->checkForExternalValueChange();
}

void GORGEAudioEditor::resized()
{
    const int kContentRightEdge = kWidth - kSideMargin - kRightPanelW;
    const int topTotal = kTopSpace + kTopBarH;

    // preset bar, top right
    {
        int rx = kWidth - kSideMargin;
        rx -= 52; initBtn.setBounds(rx, kTopSpace, 52, kTopBarH);
        rx -= 6;
        rx -= 56; saveBtn.setBounds(rx, kTopSpace, 56, kTopBarH);
        rx -= 14;
        rx -= 22; presetNextBtn.setBounds(rx, kTopSpace, 22, kTopBarH);
        rx -= 4;
        rx -= 150; presetNameBtn.setBounds(rx, kTopSpace, 150, kTopBarH);
        rx -= 4;
        rx -= 22; presetPrevBtn.setBounds(rx, kTopSpace, 22, kTopBarH);
    }

    // right panel sliders
    {
        int rpX    = kContentRightEdge + 6;
        int rpW    = kRightPanelW - 12;
        int rowH   = 40; // label + slider
        int gap    = 28;
        int totalH = kNumIoParams * rowH + (kNumIoParams - 1) * gap;
        int rpY    = topTotal + ((kHeight - topTotal) - totalH) / 2;

        for (int i = 0; i < kNumIoParams; ++i)
        {
            int y = rpY + i * (rowH + gap);
            ioSliders[i].label .setBounds(rpX, y,      rpW, 20);
            ioSliders[i].slider.setBounds(rpX, y + 20, rpW, rowH - 20);
        }
    }

    // mod pills
    {
        constexpr int pillW   = 82;
        constexpr int pillH   = 53;
        constexpr int pillGap = 10;
        const int leftW  = kContentRightEdge;
        const int totalW = kNumPills * pillW + (kNumPills - 1) * pillGap;
        const int startX = (leftW - totalW) / 2;
        const int pillY  = topTotal + (kPillRowH - pillH) / 2;

        for (int i = 0; i < kNumPills; ++i)
            pills[i]->setBounds(startX + i * (pillW + pillGap), pillY, pillW, pillH);
    }

    // viz
    vizView.setBounds(kSideMargin, topTotal + kPillRowH, kContentRightEdge - kSideMargin, kVizH);

    // Knob area
    int knobAreaY = topTotal + kPillRowH + kVizH;
    int knobAreaH = kHeight - knobAreaY;
    int leftW     = kContentRightEdge;
    int row0W     = 4 * kKnobSize + 3 * kKnobGap;
    int blockX    = (leftW - (row0W + kStaggerOffset)) / 2;
    int row0Y     = knobAreaY + (knobAreaH - kKnobSize * 2 - kKnobGap) / 2;

    int row1Y = row0Y + kKnobSize + kKnobGap;

    constexpr int kRow0DownShift = 14;
    row0Y += kRow0DownShift;

    // Row 0: OSC SYNC PWM BEND
    for (int i = 0; i < 4; ++i)
        knobs[i]->setBounds(blockX + i * (kKnobSize + kKnobGap),
                            row0Y, kKnobSize, kKnobSize);

    // Row 1: PD RM CRSP NOTCH, offset by half a knob
    for (int i = 0; i < 4; ++i)
        knobs[4 + i]->setBounds(blockX + kStaggerOffset + i * (kKnobSize + kKnobGap),
                                row1Y, kKnobSize, kKnobSize);
}

void GORGEAudioEditor::paint(juce::Graphics& g)
{
    const int kContentRightEdge = kWidth - kSideMargin - kRightPanelW;
    const int topTotal = kTopSpace + kTopBarH;

    const juce::Colour bg      (cBg());
    const juce::Colour panel   (cPanel());
    const juce::Colour panelHi (cPanelHi());
    const juce::Colour divider (cDivider());
    const juce::Colour ink     (cInk());

    g.fillAll(bg);

    // GORGE logo: Archivo Black, italic + extra shear
    {
        juce::Graphics::ScopedSaveState wordmarkState(g);
        const float shearAmt = 0.22f;
        const float pivotY   = kTopSpace + kTopBarH * 0.5f;
        g.addTransform(juce::AffineTransform::shear(-shearAmt, 0.0f).translated(shearAmt * pivotY, 0.0f));

        g.setColour(ink);
        g.setFont(gorgeFont(23.0f, GorgeWeight::Black).italicised().withExtraKerningFactor(-0.03f));

        // fake bold: draw a few times with small offsets
        static const juce::Point<float> kBoldOffsets[] = {
            { 0.0f, 0.0f }, { 0.7f, 0.0f }, { 0.0f, 0.6f }, { 0.7f, 0.6f }, { 0.35f, 0.3f }
        };
        juce::Point<float> last;
        for (auto& off : kBoldOffsets)
        {
            g.addTransform(juce::AffineTransform::translation(off.x - last.x, off.y - last.y));
            g.drawText("GORGE", 16, kTopSpace, 170, kTopBarH, juce::Justification::centredLeft, false);
            last = off;
        }
    }

    // byline
    {
        auto wordmarkFont = gorgeFont(23.0f, GorgeWeight::Black).italicised().withExtraKerningFactor(-0.03f);
        const int wordmarkW = (int) wordmarkFont.getStringWidthFloat("GORGE");

        g.setColour(cMuted());
        g.setFont(gorgeFont(19.0f, GorgeWeight::Regular));
        g.drawText("- Leo Xu 2026", 16 + wordmarkW + 10, kTopSpace, 200, kTopBarH,
                   juce::Justification::centredLeft, false);
    }

    // Pill row background
    g.setColour(panel);
    g.fillRect(0, topTotal, kContentRightEdge, kPillRowH);
    g.setColour(divider);
    g.drawHorizontalLine(topTotal + kPillRowH - 1, 0.0f, (float)kContentRightEdge);

    // Right panel
    {
        juce::ColourGradient rp(
            panelHi, (float)kContentRightEdge, 0,
            panel,   (float)(kContentRightEdge + kRightPanelW), 0, false);
        g.setGradientFill(rp);
        g.fillRect(kContentRightEdge, topTotal, kRightPanelW, kHeight - topTotal);
    }
    g.setColour(divider);
    g.drawVerticalLine(kContentRightEdge, (float)topTotal, (float)kHeight);

    // credit, bottom left
    g.setColour(cMuted().withAlpha(0.55f));
    g.setFont(gorgeFont(9.5f, GorgeWeight::Regular));
    g.drawText(GorgeCredit::kWatermark, kSideMargin, kHeight - 16,
               kContentRightEdge - kSideMargin, 14, juce::Justification::bottomLeft, false);
}

// dragged pill, drawn above all children
void GORGEAudioEditor::paintOverChildren(juce::Graphics& g)
{
    if (modDragSource >= 1 && modDragSource <= 5)
    {
        int si = modDragSource - 1;
        juce::Point<float> lp = getLocalPoint(nullptr, modDragScreenPos);
        juce::Rectangle<float> ghost(lp.x - 41.0f, lp.y - 17.0f, 82.0f, 34.0f);
        g.setColour(kSrcColours[si]);
        g.fillRoundedRectangle(ghost, 10.0f);
        g.setColour(juce::Colour(0xfff5f3ef));
        g.setFont(gorgeFont(15.0f, GorgeWeight::Bold));
        g.drawFittedText(kSrcNames[si], ghost.toNearestInt(), juce::Justification::centred, 1);
    }
}

// ---- Mod drag callbacks from ModPill ----

void GORGEAudioEditor::onModDragStarted(int src, juce::Point<float> screenPos)
{
    modDragSource    = src;
    modDragScreenPos = screenPos;
    repaint();
}

void GORGEAudioEditor::onModDragMoved(juce::Point<float> screenPos)
{
    modDragScreenPos = screenPos;

    auto hit = hitTestKnob(screenPos);
    juce::Colour dragColour = (modDragSource >= 1 && modDragSource <= 5)
        ? kSrcColours[modDragSource - 1] : juce::Colours::transparentBlack;
    for (int i = 0; i < 8; ++i)
    {
        if (knobs[i])
            knobs[i]->setModDropHover(
                hit.valid && hit.knobIdx == i &&  hit.isInner,
                hit.valid && hit.knobIdx == i && !hit.isInner,
                dragColour);
    }
    repaint();
}

void GORGEAudioEditor::onModDragEnded(juce::Point<float> screenPos)
{
    auto hit = hitTestKnob(screenPos);
    if (hit.valid && modDragSource >= 1)
        assignOrToggleMod(hit.knobIdx, hit.isInner, modDragSource);

    // Clear all hover states
    for (int i = 0; i < 8; ++i)
        if (knobs[i]) knobs[i]->setModDropHover(false, false);

    modDragSource = -1;
    repaint();
}

// ---- hit test ----

GORGEAudioEditor::HitResult GORGEAudioEditor::hitTestKnob(juce::Point<float> screenPos) const
{
    juce::Point<float> local = getLocalPoint(nullptr, screenPos);

    for (int i = 0; i < 8; ++i)
    {
        if (!knobs[i]) continue;
        auto bounds = knobs[i]->getBounds().toFloat();
        if (!bounds.contains(local)) continue;

        juce::Point<float> rel   = local - bounds.getTopLeft();
        juce::Point<float> cen   = knobs[i]->getCentrePoint();
        float dist = rel.getDistanceFrom(cen);

        float iR  = knobs[i]->getInnerRadius();
        float oR1 = knobs[i]->getOuterRingInner();
        float oR2 = knobs[i]->getOuterRingOuter();

        if (dist <= iR && kKnobDest[i][0] != 0)
            return { i, true, true };

        // 20px pad outside the ring, otherwise drops near the edge miss
        if (dist >= oR1 - 4.0f && dist <= oR2 + 20.0f && kKnobDest[i][1] != 0)
            return { i, false, true };
    }
    return {};
}

// ---- Mod assignment logic ----

void GORGEAudioEditor::assignOrToggleMod(int knobIdx, bool isInner, int srcIdx)
{
    int destVal = kKnobDest[knobIdx][isInner ? 0 : 1];
    if (destVal == 0) return;

    auto& current = isInner ? knobModInner[knobIdx] : knobModOuter[knobIdx];

    // Toggle off if same source already assigned
    if (current.srcIdx == srcIdx && current.slotN >= 0)
    {
        clearSlotParams(current.slotN);
        current = {};
        if (selectedKnobIdx == knobIdx && selectedIsInner == isInner)
            clearSelection();
        updateKnobModVisuals();
        return;
    }

    // Clear any existing mod on this ring
    if (current.slotN >= 0)
    {
        clearSlotParams(current.slotN);
        if (selectedKnobIdx == knobIdx && selectedIsInner == isInner)
            clearSelection();
    }

    int slot = findEmptySlot();
    if (slot < 0) return;  // all 16 slots full

    // new mod starts at the pill's current depth, then gets selected
    float depth = pills[srcIdx - 1]->getDepth();
    setSlotParams(slot, srcIdx, destVal, depth);
    current = { slot, srcIdx };
    selectSlot(knobIdx, isInner);

    updateKnobModVisuals();
}

void GORGEAudioEditor::onSourceDepthChanged(int srcIdx, float depth)
{
    // only writes when a slot of this source is selected
    if (selectedKnobIdx < 0) return;

    auto& m = selectedIsInner ? knobModInner[selectedKnobIdx] : knobModOuter[selectedKnobIdx];
    if (m.srcIdx != srcIdx || m.slotN < 0) return;

    // resend DEST, it's the hot inlet of the pak in the patch
    if (auto* rpDepth = slotDepthParams[m.slotN - 1])
        rpDepth->setValueNotifyingHost(rpDepth->convertTo0to1(depth));
    if (auto* rpDest = slotDestParams[m.slotN - 1])
        rpDest->setValueNotifyingHost(rpDest->getValue());

    updateKnobModVisuals();
}

void GORGEAudioEditor::selectSlot(int knobIdx, bool isInner)
{
    auto& m = isInner ? knobModInner[knobIdx] : knobModOuter[knobIdx];
    if (m.srcIdx < 1 || m.srcIdx > 5 || m.slotN < 0)
    {
        clearSelection();
        return;
    }

    selectedKnobIdx = knobIdx;
    selectedIsInner = isInner;

    float depth = 0.0f;
    if (auto* rp = slotDepthParams[m.slotN - 1])
        depth = rp->convertFrom0to1(rp->getValue());

    for (int i = 0; i < kNumPills; ++i)
        pills[i]->setDepthLabel(i == (m.srcIdx - 1) ? kDestLabel[knobIdx][isInner ? 0 : 1]
                                                     : juce::String());
    pills[m.srcIdx - 1]->getDepthSlider().setValue(depth, juce::dontSendNotification);
}

void GORGEAudioEditor::clearSelection()
{
    selectedKnobIdx = -1;
    for (int i = 0; i < kNumPills; ++i)
        pills[i]->setDepthLabel({});
}

void GORGEAudioEditor::updateKnobModVisuals()
{
    for (int k = 0; k < 8; ++k)
    {
        if (!knobs[k]) continue;

        auto applyMod = [&](KnobMod& m, bool inner) {
            if (m.srcIdx >= 1 && m.srcIdx <= 5 && m.slotN >= 0)
            {
                // per-slot depth
                float depth = 0.0f;
                if (auto* rp = slotDepthParams[m.slotN - 1])
                    depth = rp->convertFrom0to1(rp->getValue());
                ModAssignment ma { m.srcIdx - 1, depth, kSrcColours[m.srcIdx - 1] };
                if (inner) knobs[k]->setInnerMod(ma);
                else       knobs[k]->setOuterMod(ma);
            }
            else
            {
                if (inner) knobs[k]->clearInnerMod();
                else       knobs[k]->clearOuterMod();
            }
        };

        applyMod(knobModInner[k], true);
        applyMod(knobModOuter[k], false);
    }
}

// ---- RNBO slot helpers ----

int GORGEAudioEditor::findEmptySlot() const
{
    for (int s = 1; s <= 16; ++s)
    {
        auto* rp = slotDestParams[s - 1];
        if (!rp) continue;
        float actual = rp->convertFrom0to1(rp->getValue());
        if (actual < 0.5f)  // 0 = disabled
            return s;
    }
    return -1;
}

void GORGEAudioEditor::setSlotParams(int slotN, int srcIdx, int destVal, float depth)
{
    auto setP = [&](juce::RangedAudioParameter* rp, float actual) {
        if (rp)
            rp->setValueNotifyingHost(rp->convertTo0to1(actual));
    };
    // order matters: DEST triggers the connect in the patch, so it goes last
    setP(slotSrcParams[slotN - 1],   (float)srcIdx);
    setP(slotDepthParams[slotN - 1], depth);
    setP(slotDestParams[slotN - 1],  (float)destVal);
}

void GORGEAudioEditor::clearSlotParams(int slotN)
{
    // Set SLOT_DEST to 0 to disable; RNBO ignores SRC/DEPTH when DEST=0
    if (auto* rp = slotDestParams[slotN - 1])
        rp->setValueNotifyingHost(0.0f);
}

// ---- Rebuild mod state from the RNBO params ----

void GORGEAudioEditor::restoreModStateFromParams()
{
    for (int k = 0; k < 8; ++k)
    {
        knobModInner[k] = {};
        knobModOuter[k] = {};
    }

    for (int s = 1; s <= 16; ++s)
    {
        auto* pSrc   = slotSrcParams[s - 1];
        auto* pDest  = slotDestParams[s - 1];
        auto* pDepth = slotDepthParams[s - 1];
        if (!pSrc || !pDest || !pDepth) continue;

        int   destVal = (int)std::round(pDest->convertFrom0to1(pDest->getValue()));
        if (destVal == 0) continue;

        int   srcIdx  = (int)std::round(pSrc->convertFrom0to1(pSrc->getValue()));
        if (srcIdx < 1 || srcIdx > 5) continue;

        // Map destVal back to (knobIdx, isInner)
        for (int k = 0; k < 8; ++k)
        {
            if (kKnobDest[k][0] == destVal)
            {
                knobModInner[k] = { s, srcIdx };
                break;
            }
            if (kKnobDest[k][1] == destVal)
            {
                knobModOuter[k] = { s, srcIdx };
                break;
            }
        }
    }

    // keep the selection valid
    if (selectedKnobIdx >= 0)
    {
        auto& m = selectedIsInner ? knobModInner[selectedKnobIdx] : knobModOuter[selectedKnobIdx];
        if (m.slotN < 0)
        {
            clearSelection();
        }
        else if (auto* rp = slotDepthParams[m.slotN - 1])
        {
            pills[m.srcIdx - 1]->getDepthSlider().setValue(
                rp->convertFrom0to1(rp->getValue()), juce::dontSendNotification);
        }
    }

    updateKnobModVisuals();
}

// ---- Preset system ----

void GORGEAudioEditor::refreshPresetList()
{
    presetFiles.clear();
    for (auto& f : GORGEAudioProcessor::presetsDirectory().findChildFiles(juce::File::findFiles, false, "*.json"))
        presetFiles.push_back(f);

    std::sort(presetFiles.begin(), presetFiles.end(),
               [](const juce::File& a, const juce::File& b) {
                   return a.getFileNameWithoutExtension() < b.getFileNameWithoutExtension();
               });
}

void GORGEAudioEditor::loadPresetAt(int idx)
{
    if (idx < 0 || idx >= (int)presetFiles.size()) return;

    auto text = presetFiles[(size_t)idx].loadFileAsString();
    if (text.isEmpty()) return;

    processorRef.setStateInformation(text.toRawUTF8(), (int)text.getNumBytesAsUTF8());

    currentPresetIdx  = idx;
    currentPresetName = presetFiles[(size_t)idx].getFileNameWithoutExtension();
    presetNameBtn.setButtonText(currentPresetName);

    // update UI now instead of waiting for the timer
    restoreModStateFromParams();
    syncIoSlidersFromParams();
}

void GORGEAudioEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    if (presetFiles.empty())
    {
        menu.addItem(1, "(no saved presets yet)", false);
    }
    else
    {
        for (int i = 0; i < (int)presetFiles.size(); ++i)
            menu.addItem(i + 1, presetFiles[(size_t)i].getFileNameWithoutExtension(),
                         true, i == currentPresetIdx);
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetNameBtn),
        [this](int result) {
            if (result > 0)
                loadPresetAt(result - 1);
        });
}

void GORGEAudioEditor::promptSaveNewPreset()
{
    auto* aw = new juce::AlertWindow("Save Preset", "Preset name:", juce::AlertWindow::NoIcon);
    aw->addTextEditor("name", currentPresetIdx >= 0 ? currentPresetName : juce::String());
    aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw](int result) {
        std::unique_ptr<juce::AlertWindow> owned(aw);  // destroyed when this lambda returns
        if (result != 1) return;

        juce::String name = aw->getTextEditorContents("name").trim();
        if (name.isEmpty()) return;

        juce::String safe = juce::File::createLegalFileName(name);
        if (safe.isEmpty()) return;

        juce::MemoryBlock state;
        processorRef.getStateInformation(state);
        // same name overwrites
        GORGEAudioProcessor::presetsDirectory().getChildFile(safe + ".json").replaceWithText(state.toString());

        refreshPresetList();
        for (int i = 0; i < (int)presetFiles.size(); ++i)
        {
            if (presetFiles[(size_t)i].getFileNameWithoutExtension() == safe)
            {
                currentPresetIdx = i;
                break;
            }
        }
        currentPresetName = safe;
        presetNameBtn.setButtonText(currentPresetName);
    }));
}

void GORGEAudioEditor::doInit()
{
    // RNBO's initial program resets mod slots and IO params to patch defaults
    processorRef.setCurrentProgram(0);

    // then all knobs to minimum
    for (int i = 0; i < 8; ++i)
    {
        if (knobInnerParams[i]) knobInnerParams[i]->setValueNotifyingHost(0.0f);
        if (knobOuterParams[i]) knobOuterParams[i]->setValueNotifyingHost(0.0f);
    }

    currentPresetIdx  = -1;
    currentPresetName = "INIT";
    presetNameBtn.setButtonText(currentPresetName);

    restoreModStateFromParams();
    syncIoSlidersFromParams();
}

void GORGEAudioEditor::syncIoSlidersFromParams()
{
    for (int i = 0; i < kNumIoParams; ++i)
        if (auto* rp = ioParams[i])
            ioSliders[i].slider.setValue(rp->convertFrom0to1(rp->getValue()), juce::dontSendNotification);
}
