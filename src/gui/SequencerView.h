// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonStyle.h"

/**
    @file SequencerView.h

    The 16-step grid shown in the editor's sequencer strip.

    Each cell shows one step as a block of amber phosphor (v1.10.0 CRT look):
    the note name in the middle in VT323, glowing when the step is on and dim
    when it is off (an off step keeps its note), and the velocity as a row of
    blocks along the bottom. The playing step is drawn inverted, an amber block
    with dark text, like a terminal cursor; every fourth cell has a mark along
    its top edge for the beats.

    Editing (all on the message thread, written to the processor lock-free):
      - click                     toggle the step on / off
      - drag up / down            change the note, one semitone per 6 px (with the scale lock
                                  on, one note of the scale per 6 px, so it lands in the scale)
      - drag the velocity bar     change the velocity, 1 per px (velocity is the accent)
      - shift-drag or right-drag  change the velocity from anywhere in the cell
      - mouse wheel               note +/- 1 semitone or scale note (with shift: velocity +/- 4)
      - click TIE / SLD           v1.11.0: the two markers on the cell's bottom edge toggle the
                                  step's tie and slide
      - Alt-drag or Ctrl-drag     v1.16.5: the step's chance to play, 1 point per px, up = more
                                  (Cmd-drag on macOS; Alt + wheel: +/- 5). The cell's fill drops
                                  with the chance and a tag shows the number while dragging; at
                                  100% the cell is drawn as before (StepChance.h)

    v1.18.3: with STEPS lit, a step that is on but whose chord SCALE keeps silent (Harmony::fits)
    is drawn in red, its note struck through over the word SILENT; the hint over it says which
    notes are outside the scale and what to change. It keeps its frame, so it does not read as
    a step that is off. In Transpose mode the mark follows the key held.

    v1.18.3: while ARP takes the keys (NeonSynthProcessor::isArpOn()) the steps' own notes do not
    play, so a cell shows the note the arp played on it in this pass, or, until it has, a hollow box
    (a note will come) or a dash (a rest). The step's own note comes back over the word STORED while
    it is dragged or wheeled, and is in the hint. See NoteSlot.

    A step whose step key is held (StepKeys.h) is drawn like the playing step, so the grid shows
    which note the computer keyboard is sounding. Steps beyond the pattern's LENGTH are drawn dim (they keep their notes and come
    back when the pattern is made longer), and while ENTER waits for notes the step the next
    note goes to is outlined. The pattern row (PatternRow.h, .cpp) hooks in through onBeforeEdit
    (for undo) and onStepClicked (for ENTER).

    The grid keeps no pattern of its own: refresh(), called from the editor's
    timer, re-reads the 16 steps and the playhead from the processor and
    repaints only when something changed. That also keeps it in sync when a
    host loads a preset or a session.
*/
class StepGrid : public juce::Component,
                 public juce::SettableTooltipClient
{
public:
    explicit StepGrid (NeonSynthProcessor& p);

    /** Called once before each edit the grid makes, while the pattern is still as it was (undo). */
    std::function<void()> onBeforeEdit;

    /** A click on a step's body; return true to take it (ENTER picks its first step) instead of toggling. */
    std::function<bool (int step)> onStepClicked;

    /** The steps whose step keys are held (bit n for step n), drawn lit like the playing step. */
    void setHeldSteps (juce::uint32 held);

    /** The step ENTER writes next, outlined; -1 for none. */
    void setEntryCursor (int step);

    /** The pattern's length, as the grid shows it (steps beyond it are dim). */
    /** KEY and SCALE as the parameters hold them; the pattern row's tools and ENTER
        read them here too, so the grid and the row always agree. */
    int key() const noexcept   { return keyValue != nullptr ? juce::jlimit (0, 11, juce::roundToInt (keyValue->load())) : 0; }

    StepSequencer::Scale scale() const noexcept;

    int getLength() const noexcept;

    /** Re-reads the pattern and playhead; repaints if anything changed. Message thread. */
    void refresh();

    void paint (juce::Graphics& g) override;

    /** Over a silent step, why it is silent; elsewhere the grid's own hint. */
    juce::String getTooltip() override;

    /** The steps CHORD and SCALE keep silent, bit n for step n: on, within LENGTH, STEPS lit. */
    juce::uint32 getSilentSteps() const noexcept   { return silentSteps; }

    /** The hint for a step: the reason it is silent, or the grid's own. */
    juce::String hintForStep (int step) const;

    //==========================================================================
    void mouseDown (const juce::MouseEvent& e) override;

    void mouseDrag (const juce::MouseEvent& e) override;

    void mouseUp (const juce::MouseEvent& e) override;

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /** What a cell shows where its note is. Anything but `own` only while ARP takes the keys. */
    enum class NoteSlot
    {
        own,       ///< the step's own note (also while its step key sounds it)
        edited,    ///< its own note over "STORED": being dragged, or wheeled a moment ago
        arpNote,   ///< the note the arp played on it, or held on into it, in this pass
        waiting,   ///< a hollow box: on, not played yet
        rest       ///< a dash: off
    };
    NoteSlot noteSlotOf (int step) const noexcept;

    /** The note a cell shows (NoteSlot::own, edited and arpNote). */
    int noteShownOn (int step) const noexcept;

    /** The step whose chance tag shows (the Alt / Ctrl gesture is held on it), or -1. */
    int getChanceTagStep() const noexcept   { return chanceDrag ? dragStep : -1; }

private:
    static constexpr int wheelVelocityStep = 4;   // a mouse-wheel notch with Shift moves the velocity this much

    // Amber phosphor shades (from the CRT mock-up): lit text, its halo, the
    // dim text of an off step, and the inverted block of the playing step.
    static inline const juce::Colour litText   { 0xffffd28a };
    static inline const juce::Colour litGlow   { 0xffffb03c };
    static inline const juce::Colour dimText   { 0xff8a6c38 };
    static inline const juce::Colour silentText { 0xffff7a8c };   // a step its chord keeps silent, and its halo
    static inline const juce::Colour silentGlow { 0xffff3355 };
    static inline const juce::Colour headBlock { 0xffffc15e };
    static inline const juce::Colour headText  { 0xff1a0f00 };

    // The bottom of each cell, from the bottom up: the TIE / SLD markers, then the velocity bar.
    static constexpr float markerHeight = 12.0f;
    static constexpr float barTop       = 26.0f;   // the velocity bar's zone: from here to the markers

    enum class Zone { body, velocity, tie, slide };

    Zone zoneAt (int index, juce::Point<float> position) const;


    void paintStep (juce::Graphics& g, int i) const;

    void paintCell (juce::Graphics& g, int i) const;

    /** The cell's note, or what stands for it (NoteSlot). */
    void paintNoteSlot (juce::Graphics& g, int i, juce::Rectangle<float> label, bool playing, juce::Colour onText, juce::Colour onGlow) const;

    /** The strike through a silent step's note, and the word under it. */
    void paintSilentMark (juce::Graphics& g, juce::Rectangle<float> label, float noteWidth, juce::Colour ink) const;

    juce::uint32 findSilentSteps() const noexcept;

    /** The note a step's chord stands on: its own, or, tied into, that of the step the tie began on. */
    int chordRootOf (int step) const noexcept;
    Chord::Type chordType() const noexcept;

    juce::Rectangle<float> cellBounds (int index) const;

    int stepAt (juce::Point<float> position) const;

    void write (int index, const StepSequencer::Step& s);

    NeonSynthProcessor& processor;
    std::atomic<float>* lengthValue = nullptr;   // the pattern row's parameters
    std::atomic<float>* keyValue    = nullptr;
    std::atomic<float>* scaleValue  = nullptr;
    std::atomic<float>* chordValue  = nullptr;   // CHORD and its STEPS button
    std::atomic<float>* chordStepsValue = nullptr;
    std::array<StepSequencer::Step, StepSequencer::numSteps> steps {};
    int   playhead = -1;
    int   shownLength = StepSequencer::numSteps;
    int   entryCursor = -1;
    int   shownTranspose = 0;          // Transpose mode's shift, for the silent steps
    juce::uint32 silentSteps = 0;      // v1.18.3: getSilentSteps()
    bool  arpOn = false;               // v1.18.3: ARP takes the keys
    std::array<int, StepSequencer::numSteps> arpNotes = [] { std::array<int, StepSequencer::numSteps> n {}; n.fill (-1); return n; }();
    static constexpr juce::uint32 wheeledShownMs = 1000;   // STORED stays this long after a wheel notch
    int   noteDragStep = -1;           // the step whose note is being dragged
    int   wheeledStep = -1;            // the step whose note was just wheeled, and when
    juce::uint32 wheeledAt = 0;
    juce::uint32 heldSteps = 0;   // the step keys held (StepKeys.h)
    Zone  dragZone = Zone::body;
    bool  editNoted = false;   // onBeforeEdit has been called for this gesture

    int   dragStep = -1;
    bool  dragged = false;
    bool  chanceDrag = false;   // v1.16.5: the gesture is setting the chance (its tag shows)
    bool  chanceClick = false;  // the button went down with Alt / Ctrl: no toggle on release
    float dragStartY = 0.0f;
    StepSequencer::Step dragStart;
};
