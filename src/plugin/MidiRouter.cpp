// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "plugin/MidiRouter.h"
#include "plugin/PlayingSynthesiser.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

namespace
{
    // An entered note is packed into 16 bits: the note in the low byte, the velocity in the next.
    constexpr int enteredVelocityShift = 8;

    // Bytes reserved for one block's playing MIDI: far more than a block of keyboard + sequencer events
    // needs, and a further 16 bytes per sample of the largest block the host may send.
    constexpr size_t playMidiBaseBytes     = 8192;
    constexpr size_t playMidiBytesPerSample = 16;

    // Roughly what one event costs in a juce::MidiBuffer, beyond its bytes (its position and size).
    constexpr size_t playMidiEventOverhead = 8;
}

void MidiRouter::prepare (int maximumBlockSize)
{
    // Message thread (prepareToPlay), so the reservation can allocate. A block that needed more
    // than the last one's reservation doubles it here, so the audio thread stops allocating after
    // the next prepare. A block that overruns the reservation still allocates in addEvent.
    // ARP needs no more (v1.18.3): each key event gives at most one note-on (a key that starts
    // the arp's clock) and note-off, 9 bytes each, in place of or beside its own, and a step at
    // most a slide's four events, one step in hundreds of samples.
    const auto wanted = playMidiBaseBytes + playMidiBytesPerSample * (size_t) juce::jmax (0, maximumBlockSize);
    playMidiCapacity = juce::jmax (wanted, 2 * playMidiHighWater.load (std::memory_order_relaxed));
    playMidi.ensureSize (playMidiCapacity);
    sequencerMidi.ensureSize (playMidiBaseBytes);   // CHORD STEPS: the sequencer's own events, a few per block
    restartInternalClock();
    numHeldKeys    = 0;
    chordKeysDown.fill (false);
    plainKeysDown.fill (false);
    plainStepKeysDown.fill (false);
    chordRoot = -1;
    chordSounding = {};
    lastChord = {};
    pressureOwner.fill (-1);
    sequencerChords.reset();
    stepKeyChords.reset();
    shownBy = ShownBy::keyboard;
    shownRoot = -1;
    chordShown.store (0, std::memory_order_relaxed);
    keysDown = {};
    for (auto& word : keysDownShown)
        word.store (0, std::memory_order_relaxed);
    arpKeys.clear();
    arp.prepare();
    wasArping = false;
    arpClockRunning = false;
}

void MidiRouter::keyboardNoteOff (int note, int position) noexcept
{
    if (chordKeysDown[(size_t) note])
        chordKeyUp (note, position);
    else if (! isOnlyTheChords (note))
    {
        plainKeysDown[(size_t) note] = false;
        playMidi.addEvent (juce::MidiMessage::noteOff (keyboardChannel, note), position);
    }
}

bool MidiRouter::isOnlyTheChords (int key) const noexcept
{
    const auto end = chordSounding.note.begin() + chordSounding.count;
    return ! plainKeysDown[(size_t) key] && std::find (chordSounding.note.begin(), end, key) != end;
}

void MidiRouter::releaseChord (int position) noexcept
{
    for (int i = 0; i < chordSounding.count; ++i)
        playMidi.addEvent (juce::MidiMessage::noteOff (keyboardChannel, chordSounding.note[(size_t) i]), position);
    if (chordSounding.count > 0)
        lastChord = chordSounding;
    chordSounding = {};
}

void MidiRouter::chordKeyDown (int root, juce::uint8 velocity, int position, const Controls& controls) noexcept
{
    chordKeysDown[(size_t) root] = true;
    releaseChord (position);   // newest key wins

    const auto notes = Chord::build (controls.chord, root, controls.key, controls.scale);
    const int played = juce::jmin (notes.count, juce::jmax (1, controls.voiceLimit));   // the top notes drop

    // v1.18.2 scale-only chords: with SCALE on, a chord with a note outside the scale is not
    // played. The key stays silent and the header says why (Diatonic always fits).
    if (! Harmony::fits (notes, controls.key, controls.scale))
    {
        chordRoot = root;
        publishChord (controls.chord, notes, 0, true);
        shownBy = ShownBy::keyboard;
        shownRoot = root;
        return;
    }

    for (int i = 0; i < played; ++i)
    {
        const int note = notes.note[(size_t) i];
        // GLIDE: each note slides from its counterpart in the last chord (the top one when that
        // chord had fewer notes). The first chord glides from the last key, as any note does.
        if (lastChord.count > 0)
            synth.setGlideFromForNote (note, lastChord.note[(size_t) juce::jmin (i, lastChord.count - 1)]);
        playMidi.addEvent (juce::MidiMessage::noteOn (keyboardChannel, note, velocity), position);
        chordSounding.note[(size_t) chordSounding.count++] = note;
    }

    plainKeysDown[(size_t) root] = false;   // the root's note is the chord's now, and ends with it
    chordRoot = root;
    releasePressureOwnership (root);   // a new chord on the same key replaces the old one's
    for (int i = 0; i < chordSounding.count; ++i)
        pressureOwner[(size_t) chordSounding.note[(size_t) i]] = root;
    publishChord (controls.chord, notes, played);
    shownBy = ShownBy::keyboard;
    shownRoot = root;
}

void MidiRouter::releasePressureOwnership (int key) noexcept
{
    for (auto& owner : pressureOwner)
        if (owner == key)
            owner = -1;
}

void MidiRouter::chordKeyUp (int key, int position) noexcept
{
    chordKeysDown[(size_t) key] = false;
    if (std::exchange (plainKeysDown[(size_t) key], false))   // pressed again with CHORD off: its own note
        playMidi.addEvent (juce::MidiMessage::noteOff (keyboardChannel, key), position);
    if (key != chordRoot)
        return;   // an older key: its chord was replaced when the newer one went down
    releaseChord (position);
    chordRoot = -1;
    if (shownBy == ShownBy::keyboard)   // a step chord started since has the header now
        chordShown.store (0, std::memory_order_relaxed);
}

bool MidiRouter::playStepChordEvent (StepChords& chords, int channel, bool isNoteOn, int root, juce::uint8 velocity,
                                     int position, const Controls& controls, bool slide) noexcept
{
    root &= 0x7f;
    const bool chording = controls.chordSteps && controls.chord != Chord::Type::off;
    const bool wasSilenced = std::exchange (chords.silenced[(size_t) root], false);   // a new note-on replaces it too
    if (wasSilenced)
        --chords.busy;

    if (! isNoteOn)
    {
        if (wasSilenced)   // a chord SCALE kept silent: nothing to end
        {
            if (&chords == &stepKeyChords && shownBy == ShownBy::stepKey && shownRoot == root)
                chordShown.store (0, std::memory_order_relaxed);
            return true;
        }
        if (chords.byRoot[(size_t) root].count == 0)
            return false;   // a note started before CHORD STEPS: its own note-off
        releaseStepChord (chords, channel, root, position);
        if (&chords == &stepKeyChords && shownBy == ShownBy::stepKey && shownRoot == root)
            chordShown.store (0, std::memory_order_relaxed);
        return true;
    }

    if (! chording)
        return false;

    // The same root again while its chord sounds (two step keys on one pitch; the sequencer lets
    // go of a pitch before it plays it again): the old chord ends here and the new one starts.
    // StepKeys sends one note-off for a pitch, when its last key comes up, and that ends it.
    if (chords.byRoot[(size_t) root].count > 0)
        releaseStepChord (chords, channel, root, position);

    const auto notes = Chord::build (controls.chord, root, controls.key, controls.scale);
    const int played = juce::jmin (notes.count, juce::jmax (1, controls.voiceLimit));   // the top notes drop, as on the keyboard

    // v1.18.2 scale-only chords, as on the keyboard: the step or step key stays silent.
    if (! Harmony::fits (notes, controls.key, controls.scale))
    {
        chords.silenced[(size_t) root] = true;
        ++chords.busy;   // followed until its note-off, also with CHORD STEPS switched off (issue 177)
        publishChord (controls.chord, notes, 0, true);
        shownBy = &chords == &stepKeyChords ? ShownBy::stepKey : ShownBy::sequencer;
        shownRoot = root;
        return true;
    }

    // SLIDE: each note of the new chord moves the voice of its counterpart in the chord it slides
    // from (the top one when that chord had fewer notes), as a single step moves its one voice.
    const auto* from = slide && chords.lastRoot >= 0 ? &chords.byRoot[(size_t) chords.lastRoot] : nullptr;

    auto& sounding = chords.byRoot[(size_t) root];
    for (int i = 0; i < played; ++i)
    {
        const int note = notes.note[(size_t) i];
        if (from != nullptr && from->count > 0)   // the voice this note moves, named just before it (see PlayingSynthesiser)
            playMidi.addEvent (juce::MidiMessage::controllerEvent (channel, StepSequencer::slideSourceController,
                                                                   from->note[(size_t) juce::jmin (i, from->count - 1)]), position);
        if (chords.holders[(size_t) note] < 255)
            ++chords.holders[(size_t) note];
        playMidi.addEvent (juce::MidiMessage::noteOn (channel, note, velocity), position);
        sounding.note[(size_t) sounding.count++] = note;
    }
    ++chords.busy;
    chords.lastRoot = root;

    publishChord (controls.chord, notes, played);
    shownBy = &chords == &stepKeyChords ? ShownBy::stepKey : ShownBy::sequencer;
    shownRoot = root;
    return true;
}

void MidiRouter::releaseStepChord (StepChords& chords, int channel, int root, int position) noexcept
{
    auto& sounding = chords.byRoot[(size_t) root];
    for (int i = 0; i < sounding.count; ++i)
    {
        const int note = sounding.note[(size_t) i];
        auto& holders = chords.holders[(size_t) note];
        holders = (juce::uint8) juce::jmax (0, holders - 1);
        if (holders == 0)
            playMidi.addEvent (juce::MidiMessage::noteOff (channel, note), position);
    }
    sounding = {};
    --chords.busy;
}

// ChordShown packed in 64 bits: bytes 0-3 the notes, byte 4 their count, byte 5 how many
// play, byte 6 the type (0 = Off: nothing sounding), byte 7 bit 0 silent (v1.18.2).
void MidiRouter::publishChord (Chord::Type type, const Chord::Notes& notes, int played, bool silent) noexcept
{
    juce::uint64 packed = 0;
    for (int i = 0; i < notes.count; ++i)
        packed |= (juce::uint64) (notes.note[(size_t) i] & 0xff) << (8 * i);
    packed |= (juce::uint64) notes.count << 32;
    packed |= (juce::uint64) played << 40;
    packed |= (juce::uint64) type << 48;
    packed |= (juce::uint64) (silent ? 1 : 0) << 56;
    chordShown.store (packed, std::memory_order_relaxed);
}

MidiRouter::ChordShown MidiRouter::getChordShown() const noexcept
{
    const auto packed = chordShown.load (std::memory_order_relaxed);
    ChordShown shown;
    shown.type = (Chord::Type) ((packed >> 48) & 0xff);
    if (shown.type == Chord::Type::off)
        return {};
    shown.notes.count = juce::jlimit (0, Chord::maxNotes, (int) ((packed >> 32) & 0xff));
    for (int i = 0; i < shown.notes.count; ++i)
        shown.notes.note[(size_t) i] = (int) ((packed >> (8 * i)) & 0xff);
    shown.played = juce::jlimit (0, shown.notes.count, (int) ((packed >> 40) & 0xff));
    shown.silent = ((packed >> 56) & 1) != 0;
    return shown;
}

int MidiRouter::getHeldKeys (std::array<int, 16>& held) const noexcept
{
    int count = 0;
    for (int w = 0; w < 2; ++w)
    {
        const auto word = keysDownShown[(size_t) w].load (std::memory_order_relaxed);
        for (int b = 0; b < 64 && count < (int) held.size(); ++b)
            if ((word >> b) & 1)
                held[(size_t) count++] = w * 64 + b;
    }
    return count;
}

void MidiRouter::trackHeldKey (int note, bool isDown) noexcept
{
    // Remove the key if present, then (for a key-down) append it as the most recent.
    for (int i = 0; i < numHeldKeys; ++i)
    {
        if (heldKeys[(size_t) i] == note)
        {
            for (int j = i + 1; j < numHeldKeys; ++j)
                heldKeys[(size_t) (j - 1)] = heldKeys[(size_t) j];
            --numHeldKeys;
            break;
        }
    }

    if (! isDown)
        return;

    // Full (16 keys down, or latched by HOLD, which never lets one go): the oldest is forgotten,
    // so the newest key always steers the pattern, as PlayingSynthesiser does for mono legato.
    if (numHeldKeys == (int) heldKeys.size())
    {
        for (int j = 1; j < numHeldKeys; ++j)
            heldKeys[(size_t) (j - 1)] = heldKeys[(size_t) j];
        --numHeldKeys;
    }
    heldKeys[(size_t) numHeldKeys++] = note;
}

void MidiRouter::releaseHeldNotes (SequencerMode mode) noexcept
{
    // HOLD switched off. Each kept-back note-off goes to the synth (which
    // ignores one for a note no longer sounding) and, in Transpose mode, lets go of the key.
    for (int note = 0; note < (int) notesHeldByHold.size(); ++note)
    {
        if (! notesHeldByHold[(size_t) note])
            continue;
        notesHeldByHold[(size_t) note] = false;
        setKeyDown (note, false);
        synth.forgetKey (note);   // its key is up: the note-off below must not step a LEGATO voice back to it
        keyboardNoteOff (note, 0);   // a CHORD root's ends its chord
        if (mode == SequencerMode::transpose)
            trackHeldKey (note, false);
    }
}

void MidiRouter::pushEnteredNote (int note, int velocity) noexcept
{
    const auto scope = enteredNotesFifo.write (1);
    if (scope.blockSize1 > 0)
        enteredNotes[(size_t) scope.startIndex1] = (juce::uint16) ((velocity << enteredVelocityShift) | note);
}

bool MidiRouter::popEnteredNote (int& note, int& velocity) noexcept
{
    const auto scope = enteredNotesFifo.read (1);
    if (scope.blockSize1 == 0)
        return false;
    const auto packed = enteredNotes[(size_t) scope.startIndex1];
    note = packed & 0x7f;
    velocity = (packed >> enteredVelocityShift) & 0x7f;
    return true;
}

bool MidiRouter::pushStepKey (int note, int velocity) noexcept
{
    const auto scope = stepKeysFifo.write (1);
    if (scope.blockSize1 == 0)
        return false;
    stepKeyEvents[(size_t) scope.startIndex1] = (juce::uint16) ((juce::jlimit (0, StepSequencer::maxMidiValue, velocity) << enteredVelocityShift)
                                                                | juce::jlimit (0, StepSequencer::maxMidiValue, note));
    return true;
}

void MidiRouter::playStepKeys (const Controls& controls) noexcept
{
    // Everything the editor queued since the last block, at its first sample, in order.
    const auto scope = stepKeysFifo.read (stepKeysFifo.getNumReady());
    const auto play = [this, &controls] (int start, int count)
    {
        for (int i = start; i < start + count; ++i)
        {
            const auto packed   = stepKeyEvents[(size_t) i];
            const int  note     = packed & 0x7f;
            const int  velocity = (packed >> enteredVelocityShift) & 0x7f;
            // CHORD STEPS: a step key plays its step's chord (each key its own, as pads do).
            const bool isNoteOn = velocity > 0;
            const bool isChord = (controls.chordSteps || stepKeyChords.busy > 0)
                              && playStepChordEvent (stepKeyChords, stepKeyChannel, isNoteOn, note, (juce::uint8) velocity, 0, controls, false);

            // Two step keys on one pitch send one note-off. When the first played its single note and
            // the second a chord SCALE keeps silent, that note-off ends the single note as well.
            auto& plainDown = plainStepKeysDown[(size_t) note];
            const bool chordHasPitch = stepKeyChords.byRoot[(size_t) note].count > 0;   // and ends it
            const bool endsPlain = ! isNoteOn && plainDown;
            plainDown = isNoteOn && ! chordHasPitch && (plainDown || ! isChord);
            if (isChord && ! endsPlain)
                continue;
            playMidi.addEvent (velocity > 0 ? juce::MidiMessage::noteOn (stepKeyChannel, note, (juce::uint8) velocity)
                                            : juce::MidiMessage::noteOff (stepKeyChannel, note), 0);
        }
    };
    play (scope.startIndex1, scope.blockSize1);
    play (scope.startIndex2, scope.blockSize2);
}

//==============================================================================
// Arpeggiator (v1.18.3, see the header)

void MidiRouter::startArp (const Controls& controls) noexcept
{
    // The steps' own notes end here, and so do the keys sounding now: they are the arp's from this
    // block on (a key held, or latched by HOLD, would otherwise drone under it). The keys leave
    // the synth's stack first, so no note-off steps a LEGATO voice back to one of them.
    releaseSequencer (controls);
    sequencerChords.reset();

    for (int i = 0; i < chordSounding.count; ++i)
        synth.forgetKey (chordSounding.note[(size_t) i]);
    const auto forEachKeyDown = [this] (auto&& action)
    {
        for (int note = 0; note < StepSequencer::numMidiNotes; ++note)
            if ((keysDown[(size_t) (note >> 6)] >> (note & 63)) & 1)
                action (note);
    };
    forEachKeyDown ([this] (int note) { synth.forgetKey (note); });
    releaseChord (0);
    chordRoot = -1;
    forEachKeyDown ([this] (int note) { playMidi.addEvent (juce::MidiMessage::noteOff (keyboardChannel, note), 0); });
    plainKeysDown.fill (false);

    arpClockRunning = false;
}

void MidiRouter::stopArp (const Controls& controls) noexcept
{
    releaseSequencer (controls);
    arp.setPool ({});
    arpClockRunning = false;
    chordShown.store (0, std::memory_order_relaxed);   // the arp's chord; a key held now plays again when it is next pressed

    // A key HOLD keeps has no chord of its own left to end: pressed again, it is a new key.
    for (size_t note = 0; note < chordKeysDown.size(); ++note)
        chordKeysDown[note] = chordKeysDown[note] && ! notesHeldByHold[note];
}

void MidiRouter::releaseSequencer (const Controls& controls) noexcept
{
    sequencerMidi.clear();
    sequencer.releaseAll (sequencerMidi, 0);
    forwardSequencerMidi (0, controls);
}

void MidiRouter::updateArpPool (int position, const Controls& controls) noexcept
{
    const bool hadNotes = arp.hasNotes();
    const auto* newest = arpKeys.newest();

    // CHORD: the newest key's chord, every note of it (they play one at a time, so VOICES drops
    // none). One that SCALE silences leaves the pool empty, and the header says why.
    Arpeggiator::Pool pool;
    if (controls.chord == Chord::Type::off || newest == nullptr)
    {
        pool = Arpeggiator::poolOf (arpKeys);
        chordShown.store (0, std::memory_order_relaxed);
    }
    else
    {
        const auto notes = Chord::build (controls.chord, newest->note, controls.key, controls.scale);
        const bool silent = ! Harmony::fits (notes, controls.key, controls.scale);
        for (int i = 0; i < notes.count && ! silent; ++i)
            pool.add (notes.note[(size_t) i], Arpeggiator::placeOf (*newest, i));
        publishChord (controls.chord, notes, silent ? 0 : notes.count, silent);
    }
    shownBy = ShownBy::keyboard;
    shownRoot = -1;
    arp.setPool (pool);

    // With RUN off the pool runs the clock. It stops at this very sample, also when the next event
    // here fills the pool again; the note sounding runs out its gate.
    if (hadNotes && ! arp.hasNotes() && ! controls.sequencerOn)
    {
        sequencerMidi.clear();
        sequencer.stopClock (sequencerMidi, position);
        forwardSequencerMidi (0, controls);
        arpClockRunning = false;
    }
}

void MidiRouter::seedArpFromHost (const Clock& clock, double sampleRate) noexcept
{
    // The arp starts on its own clock (SYNC off) while the host plays: Random and the steps' chance start
    // from the host's place, so the same render draws the same notes. With no host playing there is nothing to repeat.
    if (clock.playHead == nullptr)
        return;
    if (const auto position = clock.playHead->getPosition(); position.hasValue() && position->getIsPlaying())
    {
        const auto ppq = position->getPpqPosition();
        const auto bpm = position->getBpm();
        if (ppq.hasValue() && bpm.hasValue())
            if (const double sample = *ppq * 60.0 * sampleRate / *bpm; std::isfinite (sample))
            {
                const auto startSample = (juce::int64) juce::jlimit (-9.0e18, 9.0e18, std::round (sample)) + arpPosition;
                arp.seed (startSample);
                sequencer.seedChance (startSample);
            }
    }
}

void MidiRouter::playArpUntil (int position, const Controls& controls, const Clock& clock) noexcept
{
    const int numSamples = position - arpPosition;
    if (numSamples <= 0)
        return;

    StepSequencer::Transport transport;
    if (clock.followsHost && clock.transport.playing)
    {
        // The playing host's beat: RUN on follows it as ever; RUN off, while there are notes.
        // A host that starts under the arp's own clock takes it over without a cut.
        transport = clock.transport;
        transport.beat += (double) arpPosition * transport.bpm / (60.0 * controls.sampleRate);
        transport.playing = controls.sequencerOn || arp.hasNotes();
        transport.letNotesFinish = arpClockRunning || ! transport.playing;
        arpClockRunning = false;
        arp.setSeedOnRestart (true);
    }
    else if (controls.sequencerOn || arp.hasNotes())
    {
        // The internal clock: RUN's, or the arp's own from beat 0 at the first key's sample.
        if (! controls.sequencerOn && ! arpClockRunning)
        {
            restartInternalClock();
            followInternalTempo (controls, clock.hostTempo);
            if (std::exchange (drawsRestart, false))
            {
                arp.seed (0);
                sequencer.seedChance (0);
            }
            seedArpFromHost (clock, controls.sampleRate);
        }
        arpClockRunning = true;
        arp.setSeedOnRestart (controls.sequencerOn);
        transport = { true, internalBeatAt (internalSamples, controls.sampleRate), internalTempo };
        transport.keepChanceDraws = ! controls.sequencerOn;
        internalSamples += numSamples;
    }
    else
    {
        transport.letNotesFinish = true;   // no notes, no clock
        arpClockRunning = false;
    }

    sequencerMidi.clear();
    sequencer.process (sequencerMidi, numSamples, transport, sequencerSettings (controls), &arp);
    forwardSequencerMidi (arpPosition, controls);
    arpPosition = position;
}

//==============================================================================
const juce::MidiBuffer& MidiRouter::buildPlayMidi (const juce::MidiBuffer& input, int numSamples,
                                                   const Controls& settingsNow, juce::AudioPlayHead* playHead) noexcept
{
    playMidi.clear();

    // ARP (v1.18.3): paused while ENTER takes the keys. CHORD STEPS has no effect while it plays.
    const bool arping = settingsNow.arp != Arpeggiator::Order::off && ! noteEntryArmed.load (std::memory_order_relaxed);
    auto controls = settingsNow;
    controls.chordSteps = controls.chordSteps && ! arping;
    synth.setChordPressure (controls.chord != Chord::Type::off);

    // @code seqOn=controls.sequencerOn:bool seqMode=controls.sequencerMode:index
    const bool sequencerOn = controls.sequencerOn;
    const auto mode = arping ? SequencerMode::replace   // the keys are the arp's
                             : sequencerOn ? controls.sequencerMode : SequencerMode::layer;

    if (mode != SequencerMode::transpose)
        numHeldKeys = 0;   // forget keys held under another mode
    // @end

    // The step keys come next, on a clean slate: ARP switched on or off since the last block.
    if (arping != wasArping)
    {
        if (arping)
            startArp (controls);
        else
            stopArp (controls);
        wasArping = arping;
    }

    // 0. Step keys from the editor: they play in every mode, and HOLD and ENTER never see them.
    //    With none queued (always, unless the window has the keyboard) nothing is added.
    playStepKeys (controls);

    // HOLD: like a sustain pedal for the keyboard. While it is on, keyboard
    // note-offs are kept back (below); switching it off sends them all, at the block's first
    // sample. The sequencer's notes are made after this and never pass through it. Off (the
    // default), nothing here runs and the keyboard path is exactly v1.10.1's.
    const bool holding = controls.hold;
    if (wasHolding && ! holding)
    {
        releaseHeldNotes (mode);
        arpKeys.dropLatched();
    }
    wasHolding = holding;

    // The internal clock restarts at beat 0 each time the sequencer is switched on.
    if (sequencerOn && ! wasSequencerOn)
        restartInternalClock();
    wasSequencerOn = sequencerOn;

    const auto clock = readHostClock (controls, playHead);
    if (arping)
    {
        // A stopped host holds back RUN's pattern but not the arp: held keys play on the arp's own
        // clock, RUN lit or not, until the transport starts.
        controls.sequencerOn = sequencerOn && ! (clock.followsHost && ! clock.transport.playing);
        arp.setOrder (controls.arp, controls.arpOctaves);
        followInternalTempo (controls, controls.sequencerOn ? 0.0 : clock.hostTempo);
        arpPosition = 0;
        updateArpPool (0, controls);

        const bool onHost = clock.followsHost && clock.transport.playing;
        sequencerTempo.store ((float) (onHost ? clock.transport.bpm : internalTempo), std::memory_order_relaxed);
        sequencerFollowsHost.store (onHost || (! controls.sequencerOn && clock.hostTempo > 0.0), std::memory_order_relaxed);
        sequencerTranspose.store (0, std::memory_order_relaxed);
    }

    // 1. Keyboard input. Layer passes everything through; Replace and Transpose
    //    keep controllers, pitch bend and so on, but take note-ons out of the
    //    synth's path (Transpose uses them to steer the pattern instead).
    //
    //    Note-offs reach the synth in every mode: a key pressed in Layer and
    //    released after switching to Replace or Transpose (or after turning the
    //    sequencer on) must still stop its voice. juce::Synthesiser ignores a
    //    note-off for a note that isn't sounding, so this is harmless.
    //    SysEx is dropped: the synth ignores it, and a large dump could
    //    outgrow playMidi's preallocated capacity on the audio thread.
    //
    //    Keyboard messages are moved to MIDI channel 1, whatever channel they
    //    arrived on. The sequencer owns channel 16; juce::Synthesiser matches
    //    note-offs by channel and note, so a keyboard on channel 16 would
    //    otherwise have its notes cut off by the sequencer playing the same
    //    pitch. The synth has no per-channel behaviour of its own, so nothing
    //    else changes (a sustain pedal still holds the keyboard's notes).
    for (const auto event : input)
    {
        if (event.numBytes <= 0 || event.data[0] == 0xf0)
            continue;   // empty or SysEx

        juce::uint8 bytes[3] = {};
        const int numBytes = juce::jmin (event.numBytes, 3);
        std::memcpy (bytes, event.data, (size_t) numBytes);

        if (event.numBytes <= 3 && bytes[0] >= 0x80 && bytes[0] < 0xf0)
            bytes[0] = (juce::uint8) ((bytes[0] & 0xf0) | (keyboardChannel - 1));

        const int  status  = numBytes >= 3 ? (bytes[0] & 0xf0) : 0;
        const bool noteOn  = status == 0x90 && bytes[2] > 0;
        const bool noteOff = status == 0x80 || (status == 0x90 && bytes[2] == 0);

        if (noteOn)
            setKeyDown (bytes[1], true);
        else if (noteOff && ! holding)
            setKeyDown (bytes[1], false);

        // ARP: play up to this event's sample from the keys held so far, then change the pool.
        // The keys are followed with ARP off too, so that switching it on finds the ones held.
        // All sound / notes off (a host's panic) lets go of them all: no note-off need follow.
        const bool allOff = status == 0xb0 && (bytes[1] == 120 || bytes[1] == 123);
        if (noteOn || noteOff || allOff)
        {
            if (arping)
                playArpUntil (juce::jlimit (0, numSamples, event.samplePosition), controls, clock);
            if (noteOn)
                arpKeys.press (bytes[1] & 0x7f);
            else if (noteOff)
                arpKeys.release (bytes[1] & 0x7f, holding);
            else
                arpKeys.clear();
            if (arping)
                updateArpPool (arpPosition, controls);
        }

        // @code hold=holding:bool
        // HOLD: the key stays down for the synth, and for Transpose mode too
        // (the pattern goes on playing, latched), until HOLD is switched off.
        if (noteOff && holding)
        {
            notesHeldByHold[(size_t) (bytes[1] & 0x7f)] = true;
            continue;
        }
        // @end

        if ((noteOn || noteOff) && mode == SequencerMode::transpose)
            trackHeldKey (bytes[1], noteOn);

        if (noteOn && noteEntryArmed.load (std::memory_order_relaxed))
            pushEnteredNote (bytes[1], bytes[2]);

        // CHORD: a key pressed while it was on ends its chord when it comes up; a new key
        // that reaches the synth plays a chord instead of its note.
        if (noteOff && chordKeysDown[(size_t) (bytes[1] & 0x7f)])
        {
            chordKeyUp (bytes[1] & 0x7f, event.samplePosition);
            continue;
        }
        if (noteOn && mode == SequencerMode::layer && controls.chord != Chord::Type::off)
        {
            chordKeyDown (bytes[1] & 0x7f, bytes[2], event.samplePosition, controls);
            continue;
        }

        // CHORD (v1.17.0 fix): polyphonic pressure on a chord's key presses every note of that chord
        // still following it, as channel pressure does (the synth sends poly pressure by pitch). A
        // key whose own pitch now belongs to another key's chord has no voice of its own: its
        // pressure goes nowhere. Otherwise (CHORD never used) the message passes as it always has.
        if (status == 0xa0)
        {
            const int key = bytes[1] & 0x7f;
            bool isChordKey = false;
            for (int pitch = 0; pitch < (int) pressureOwner.size(); ++pitch)
                isChordKey = isChordKey || (pitch != key && pressureOwner[(size_t) pitch] == key);
            if (isChordKey)
            {
                for (int pitch = 0; pitch < (int) pressureOwner.size(); ++pitch)
                    if (pressureOwner[(size_t) pitch] == key)
                        playMidi.addEvent (juce::MidiMessage::aftertouchChange (keyboardChannel, pitch, bytes[2] & 0x7f), event.samplePosition);
                continue;
            }
            if (pressureOwner[(size_t) key] >= 0 && pressureOwner[(size_t) key] != key)
                continue;
        }
        if (noteOn)
        {
            // A plain press of this key: its pressure is its own again. Replace and Transpose keep
            // the note from the synth, so the key then follows nothing.
            const int key = bytes[1] & 0x7f;
            releasePressureOwnership (key);
            if (mode == SequencerMode::layer)
            {
                pressureOwner[(size_t) key] = key;
                plainKeysDown[(size_t) key] = key != chordRoot || chordSounding.count == 0;   // else its sounding chord ends it
            }
        }

        if (noteOff)
        {
            if (isOnlyTheChords (bytes[1] & 0x7f))
                continue;
            plainKeysDown[(size_t) (bytes[1] & 0x7f)] = false;   // its note-off passes here
        }

        if (! noteOn || mode == SequencerMode::layer)
        {
            if (event.numBytes <= 3)
                playMidi.addEvent (bytes, numBytes, event.samplePosition);
            else
                playMidi.addEvent (event.data, event.numBytes, event.samplePosition);   // longer system messages, unchanged
        }
    }

    // 2. The sequencer: the arp's, for what is left of the block, or its own notes.
    if (arping)
        playArpUntil (numSamples, controls, clock);
    else
        playSequencer (numSamples, controls, clock, mode);
    arp.publish (arping && sequencer.getCurrentStep() >= 0);

    // A sequencer chord stays on the header until the next one, so the name does not blink with
    // the gate, and goes when the sequencer stops or CHORD STEPS no longer applies.
    if (shownBy == ShownBy::sequencer && shownRoot >= 0
        && (! sequencerOn || ! controls.chordSteps || controls.chord == Chord::Type::off))
    {
        chordShown.store (0, std::memory_order_relaxed);
        shownRoot = -1;
    }

    for (size_t w = 0; w < keysDown.size(); ++w)
        keysDownShown[w].store (keysDown[w], std::memory_order_relaxed);

    // Record how much this block needed, for the next prepare() to reserve (no allocation here).
    size_t used = 0;
    for (const auto event : playMidi)
        used += (size_t) event.numBytes + playMidiEventOverhead;
    if (used > playMidiHighWater.load (std::memory_order_relaxed))
        playMidiHighWater.store (used, std::memory_order_relaxed);

    return playMidi;
}

// Musical time: the host transport when Sync is on and the host reports one (a DAW), otherwise the
// internal clock at the Tempo parameter (the Standalone, or Sync off).
MidiRouter::Clock MidiRouter::readHostClock (const Controls& controls, juce::AudioPlayHead* playHead) noexcept
{
    Clock clock;
    clock.playHead = playHead;

    // @code seqSync=controls.sync:bool
    if (controls.sync)
    {
        if (auto* hostPlayHead = playHead)
        {
            if (const auto position = hostPlayHead->getPosition(); position.hasValue())
            {
    // @end
                const auto ppq = position->getPpqPosition();
                const auto bpm = position->getBpm();

                if (bpm.hasValue() && std::isfinite (*bpm))
                    clock.hostTempo = *bpm;   // the arp's own clock takes it, also from a stopped host
                if (ppq.hasValue() && bpm.hasValue())
                {
                    clock.transport   = { position->getIsPlaying(), *ppq, *bpm };
                    clock.followsHost = true;
                }
            }
        }
    }
    return clock;
}

void MidiRouter::followInternalTempo (const Controls& controls, double hostTempo) noexcept
{
    // The beat is worked out from the samples counted since the last tempo change, not
    // summed block by block: a running sum gathers rounding error with every block, which
    // at one-sample blocks and 192 kHz put a step one sample late (SweepTests). v1.11.0.
    // @code seqTempo=controls.tempo
    const double tempo = hostTempo > 0.0 ? hostTempo : controls.tempo;
    if (! juce::exactlyEqual (tempo, internalTempo))
    {
        internalBeatOrigin = internalBeatAt (internalSamples, controls.sampleRate);
        internalSamples    = 0;
        internalTempo      = tempo;
    }
    // @end
}

StepSequencer::Settings MidiRouter::sequencerSettings (const Controls& controls) noexcept
{
    StepSequencer::Settings settings;
    settings.rate  = controls.rate;
    settings.swing = controls.swing;
    settings.gate  = controls.gate;
    settings.length = controls.length;   // 16, the default, plays as before
    return settings;
}

void MidiRouter::playSequencer (int numSamples, const Controls& controls, const Clock& clock, SequencerMode mode) noexcept
{
    auto transport = clock.transport;
    if (! clock.followsHost)
    {
        followInternalTempo (controls, 0.0);
        transport = { true, internalBeatAt (internalSamples, controls.sampleRate), internalTempo };
        internalSamples += numSamples;
    }

    transport.playing = transport.playing && controls.sequencerOn;   // switching off releases sounding notes
    sequencerTempo.store ((float) transport.bpm, std::memory_order_relaxed);
    sequencerFollowsHost.store (clock.followsHost, std::memory_order_relaxed);

    // The sequencer's own events.
    auto settings = sequencerSettings (controls);
    if (mode == SequencerMode::transpose)
    {
        // Steered by the most recently pressed key that is still held; silent with no key down.
        settings.triggersEnabled = numHeldKeys > 0;
        settings.transpose = numHeldKeys > 0 ? heldKeys[(size_t) (numHeldKeys - 1)] - transposeReferenceNote : 0;
    }

    sequencerTranspose.store (settings.transpose, std::memory_order_relaxed);   // the grid marks silent steps by it

    // CHORD STEPS: the sequencer plays into a buffer of its own and each of its notes becomes a
    // chord on the way to the synth. Off with nothing sounding (the default), it plays straight
    // into playMidi, as before.
    // @code chordSteps=controls.chordSteps:bool
    if ((controls.chordSteps && controls.chord != Chord::Type::off) || sequencerChords.busy > 0)
        playSequencerChords (numSamples, transport, settings, controls);
    else
        sequencer.process (playMidi, numSamples, transport, settings);
    // @end
}

void MidiRouter::playSequencerChords (int numSamples, const StepSequencer::Transport& transport,
                                      const StepSequencer::Settings& settings, const Controls& controls) noexcept
{
    sequencerMidi.clear();
    sequencer.process (sequencerMidi, numSamples, transport, settings);
    forwardSequencerMidi (0, controls);
}

void MidiRouter::forwardSequencerMidi (int offset, const Controls& controls) noexcept
{
    // A slide arrives as CC 68 = 127, the new note-on, the old note-off, CC 68 = 0, on one sample
    // (see PlayingSynthesiser): the note-on between the marks slides from the last chord.
    bool slide = false;
    for (const auto event : sequencerMidi)
    {
        const auto* data = event.data;
        const int status = event.numBytes == 3 ? (data[0] & 0xf0) : 0;
        if (status == 0xb0 && data[1] == StepSequencer::slideController)
            slide = data[2] >= 64;

        const bool isNoteOn  = status == 0x90 && data[2] > 0;
        const bool isNoteOff = status == 0x80 || (status == 0x90 && data[2] == 0);
        if ((isNoteOn || isNoteOff)
            && playStepChordEvent (sequencerChords, (data[0] & 0x0f) + 1, isNoteOn, data[1], data[2],
                                   event.samplePosition + offset, controls, slide))
            continue;

        playMidi.addEvent (data, event.numBytes, event.samplePosition + offset);
    }
}
