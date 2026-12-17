// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cstdlib>

/**
    MIDI learn (v1.16.2): a hardware knob or fader plays a control of the window. Right-click a
    control, choose LEARN, move a knob: the control follows that CC from then on (FORGET undoes it).

    One CC drives one parameter, and a parameter follows at most one CC. Both absolute and relative
    controllers work: a new mapping listens to its first two messages. The same value twice means
    an endless encoder sending steps (around 64, or 1 and 127), anything else an absolute knob or
    fader; the first message only tells which, and moves nothing.

    The mappings are a property of the session's state ("midiLearn", by parameter ID), like the
    view settings: saved with a project, kept when a preset loads (a preset is a sound, not a
    controller setup). The last mapping made also goes to Documents/NeonSynth/MIDI learn.txt,
    and a new instance starts from it.

    Threads: process() runs on the audio thread and is lock-free (atomics only; the parameter
    is set with setValueNotifyingHost, as a host's automation would be). arm(), forget() and the
    rest run on the message thread. A mapping learnt on the audio thread reaches the state when
    the message thread calls syncToState() (the editor's timer does).
*/
class MidiLearn : private juce::ValueTree::Listener
{
public:
    static constexpr int numControllers = 120;   ///< CC 0-119; 120-127 are channel mode messages
    static inline const juce::Identifier stateId { "midiLearn" };

    /** How a mapped controller sends its value. */
    enum class Mode { unknown = 0, absolute = 1, relativeOffset = 2, relativeTwosComplement = 3 };

    MidiLearn (juce::AudioProcessor& processor, juce::AudioProcessorValueTreeState& apvts);
    ~MidiLearn() override;

    /** Where the starting mapping of a new instance is kept; an empty File (tests) keeps none. */
    void setDefaultFile (const juce::File& file);
    static juce::File defaultFileLocation();

    //==========================================================================
    // Audio thread.

    /** Reads this block's controllers: learns the armed parameter's CC, and moves mapped parameters. */
    void process (const juce::MidiBuffer& midi) noexcept;

    //==========================================================================
    // Message thread.

    /** The next CC received is learnt for this parameter (an index into getParameters()). */
    void arm (int parameterIndex) noexcept;
    void cancel() noexcept                       { armed.store (-1, std::memory_order_relaxed); }
    int  getArmed() const noexcept               { return armed.load (std::memory_order_relaxed); }

    /** The CC this parameter follows, or -1. */
    int getController (int parameterIndex) const noexcept;

    void forget (int parameterIndex);
    void forgetAll();

    /** The ready map for an Arturia MiniLab 3 in its factory setup: faders 1-4 to ATTACK, DECAY,
        SUSTAIN, RELEASE; knobs 1-8 to CUTOFF, RESONANCE, filter ENV, filter DRIVE, LFO RATE,
        LFO -> CUTOFF, GLIDE, WIDTH. Replaces the current mapping. */
    void loadMiniLab3Map();

    /** Writes a mapping learnt since the last call into the state and the default file. */
    void syncToState();

    /** Bumped whenever a mapping changes (on either thread): the editor repaints the marks. */
    int getChangeCount() const noexcept          { return changeCount.load (std::memory_order_relaxed); }

    /** v1.18.0: the parameter a learnt controller moved last (an index into getParameters(), -1 =
        none yet) and a count bumped at every such move, so the editor's code panel can show the
        code behind a knob turned from the controller. Written on the audio thread, read on the
        message thread. */
    int getLastMovedParameter() const noexcept   { return lastMoved.load (std::memory_order_relaxed); }
    int getMoveCount() const noexcept            { return moveCount.load (std::memory_order_relaxed); }

    /** The mapping as text, "cc:parameterID:mode;..." (the state property's format). */
    juce::String toText() const;
    void fromText (const juce::String& text);

    /** For the MiniLab map and the tests: (CC, parameter ID). */
    struct Assignment { int controller; const char* parameterId; };
    static const std::array<Assignment, 12>& miniLab3Map() noexcept;

private:
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void valueTreeRedirected (juce::ValueTree&) override;
    void readFromState();
    void writeToState();
    void clearTables() noexcept;
    void apply (int controller, int value) noexcept;
    int  indexOf (const juce::String& parameterId) const;

    juce::AudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;
    juce::File defaultFile;

    std::array<std::atomic<int>, numControllers> parameterFor {};   // -1 = unmapped
    std::array<std::atomic<int>, numControllers> modeFor {};        // Mode
    std::array<std::atomic<int>, numControllers> lastValue {};      // the first message of an unknown mapping, -1 = none yet

    std::atomic<int> armed { -1 };
    std::atomic<int> changeCount { 0 };
    std::atomic<int> lastMoved { -1 }, moveCount { 0 };   // v1.18.0: the code panel's learnt moves
    int syncedCount = 0;          // message thread: the changeCount last written to the state
    bool writing = false;         // message thread: our own write, not a session's

    JUCE_DECLARE_NON_COPYABLE (MidiLearn)
};
