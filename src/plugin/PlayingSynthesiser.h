// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <utility>
#include "plugin/NeonSynthVoice.h"
#include "sequencer/StepSequencer.h"

/**
    juce::Synthesiser with NeonSynth's two ways of moving a sounding note to a new
    pitch instead of starting a new one. All its voices must be NeonSynthVoices.

    LEGATO (keyboard, with the voice limit at 1, MONO). The synth keeps a stack of the
    keyboard keys that are down, most recent last. A key pressed while another is held moves
    the sounding voice to the new note: it glides there at GLIDE time (or jumps, at GLIDE 0)
    and its envelopes, source and velocity carry on. Letting go of the key that sounds, while
    others are still down, moves the voice back to the most recent of them the same way; the
    last key up releases the note as usual. With more than one voice LEGATO does nothing: a
    poly legato would have to guess which voice a key belongs to.

    SLIDE (sequencer, on channel 16, whatever the keyboard's mode). At the step a slide goes
    into, the sequencer sends, on channel 16 and at the same sample, in this order: CC 68
    (Legato Footswitch) = 127, the new note-on, the sliding note's note-off, CC 68 = 0. A
    channel-16 note-on that arrives while CC 68 is down, and finds a voice still holding a
    channel-16 note, is taken by that voice as a legato step, exactly as LEGATO does (GLIDE
    time; at GLIDE 0 a jump in pitch with no envelope restart). The old note-off that follows
    finds no voice on its note any more and does nothing; for a slide to the same pitch it is
    swallowed instead, so the note goes on. The mark is needed because channel 16 notes can
    overlap without a slide (a gate of 100% puts the old note-off on the new note-on's sample,
    after it, and swing with a long gate overlaps by up to half a step): those must keep
    retriggering as they did before v1.11.0, and with no CC 68 they do. A slide that finds no
    held note (it was released, or stolen) starts normally.

    STEP KEYS (on StepSequencer::stepKeyChannel) take neither: they are pads, outside the
    keyboard's key stack, so a mix of step keys and keyboard keys at MONO with LEGATO never moves
    a keyboard note onto the step keys' channel, where its note-off would not find it.

    Both work through juce::Synthesiser::startVoice() on the sounding voice, after
    NeonSynthVoice::prepareLegatoStep(), so the voice's note number, channel and age are the
    synth's own bookkeeping: later note-offs, the sustain pedal and voice stealing see the
    new note as if it had been played on that voice. With LEGATO off (or the voice limit
    above 1) and no marks, every event goes to juce::Synthesiser unchanged.

    Audio thread: no allocation; the stack and the mark are plain members, guarded by the
    synth's own lock like everything else it does.
*/
class PlayingSynthesiser : public juce::Synthesiser
{
public:

    /** Audio thread, once per block: LEGATO is on and the voice limit is 1. */
    void setMonoLegato (bool shouldBeOn) noexcept   { monoLegato = shouldBeOn; }

    void noteOn (int midiChannel, int midiNoteNumber, float velocity) override
    {
        const juce::ScopedLock sl (lock);

        // Aftertouch (v1.16.2): whichever voice takes the note starts at its channel's pressure.
        const float pressure = channelPressure[(size_t) juce::jlimit (0, 16, midiChannel)];
        for (auto* voice : voices)
            static_cast<NeonSynthVoice*> (voice)->setChannelPressureAtStart (pressure);

        if (midiChannel == StepSequencer::stepKeyChannel)
        {
            // A step key is a pad: no GLIDE, no LEGATO, and it stays out of the keyboard's key stack,
            // so a keyboard note released under it is never moved onto the step key's channel.
        }
        else if (midiChannel == StepSequencer::midiChannel)
        {
            if (slideDown)
            {
                // CHORD STEPS: a chord note slides from the voice its slide-source CC named; a note
                // with none takes the most recent held voice, as a single step always has. A voice
                // moves once per slide, so a chord's notes never pile onto one voice.
                const int from = std::exchange (slideSource, -1);
                if (auto* voice = findHeldVoice (midiChannel, from, true))
                {
                    // A slide to the pitch already held: the old note-off that follows must not end it.
                    // (The sequencer turns a same-pitch slide into a tie and sends no note-on, so
                    // this is for other senders of the slide MIDI; kept as a safeguard.)
                    if (voice->getCurrentlyPlayingNote() == midiNoteNumber)
                        swallowNoteOff = midiNoteNumber;
                    legatoStep (*voice, midiChannel, midiNoteNumber, velocity);
                    markSlid (voice);
                    return;
                }
                // Nothing left to move: the note starts, and this slide leaves its voice alone too.
                juce::Synthesiser::noteOn (midiChannel, midiNoteNumber, velocity);
                markSlid (findHeldVoice (midiChannel, midiNoteNumber));
                return;
            }
        }
        else
        {
            const bool otherKeysDown = numKeysDown > 0;
            pushKey (midiNoteNumber);

            // GLIDE: whichever voice takes this note glides from the last keyboard note played,
            // or, for a CHORD note, from its counterpart in the last chord (setGlideFromForNote()).
            int glideFrom = lastKeyboardNote;
            if (auto& chordFrom = chordGlideFrom[(size_t) (midiNoteNumber & 0x7f)]; chordFrom >= 0)
                glideFrom = std::exchange (chordFrom, -1);
            for (auto* voice : voices)
                static_cast<NeonSynthVoice*> (voice)->setKeyboardGlideFrom (glideFrom);
            lastKeyboardNote = midiNoteNumber;

            // @code legato=monoLegato:bool
            if (monoLegato && otherKeysDown)
            {
                if (auto* voice = findHeldVoice (midiChannel, -1))
                {
                    legatoStep (*voice, midiChannel, midiNoteNumber, velocity);
                    return;
                }
            }
            // @end
        }

        juce::Synthesiser::noteOn (midiChannel, midiNoteNumber, velocity);
    }

    void noteOff (int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff) override
    {
        const juce::ScopedLock sl (lock);

        if (midiChannel == StepSequencer::midiChannel && midiNoteNumber == swallowNoteOff)
        {
            swallowNoteOff = -1;   // the same-pitch slide's old note-off (see noteOn())
            return;
        }

        if (midiChannel != StepSequencer::midiChannel && midiChannel != StepSequencer::stepKeyChannel)
        {
            removeKey (midiNoteNumber);

            // The key that sounds goes up while others are down: back to the most recent of them.
            if (monoLegato && numKeysDown > 0)
            {
                if (auto* voice = findHeldVoice (midiChannel, midiNoteNumber);
                    voice != nullptr && ! voice->isSustainPedalDown() && ! voice->isSostenutoPedalDown())
                {
                    legatoStep (*voice, midiChannel, keysDown[(size_t) (numKeysDown - 1)], velocity);
                    return;
                }
            }
        }

        juce::Synthesiser::noteOff (midiChannel, midiNoteNumber, velocity, allowTailOff);
    }

    void allNotesOff (int midiChannel, bool allowTailOff) override
    {
        const juce::ScopedLock sl (lock);
        if (midiChannel <= 0 || midiChannel != StepSequencer::midiChannel)
            numKeysDown = 0;
        if (midiChannel <= 0 || midiChannel == StepSequencer::midiChannel)
        {
            slideDown = false;
            swallowNoteOff = -1;
            slideSource = -1;
            numSlid = 0;
        }
        juce::Synthesiser::allNotesOff (midiChannel, allowTailOff);
    }

    /** juce::Synthesiser passes channel pressure to the voices sounding; it is kept here too,
        for the notes that start under it (v1.16.2). */
    void handleChannelPressure (int midiChannel, int value) override
    {
        {
            const juce::ScopedLock sl (lock);
            channelPressure[(size_t) juce::jlimit (0, 16, midiChannel)] = (float) juce::jlimit (0, 127, value) / 127.0f;
        }
        juce::Synthesiser::handleChannelPressure (midiChannel, value);
    }

    /** Polyphonic pressure goes by pitch. v1.17.0, with CHORD on only (setChordPressure()): when a
        voice whose key (or the pedal) still holds it plays that pitch, a released voice on the same
        pitch (the last chord's note in its release) is left alone, so it does not swell with the
        new chord. CHORD Off, or no held voice on the pitch: every voice on it hears the pressure,
        as juce::Synthesiser does (sessions without CHORD render as before). */
    void handleAftertouch (int midiChannel, int midiNoteNumber, int aftertouchValue) override
    {
        const juce::ScopedLock sl (lock);
        const auto matches = [&] (juce::SynthesiserVoice* v)
        {
            return v->getCurrentlyPlayingNote() == midiNoteNumber && (midiChannel <= 0 || v->isPlayingChannel (midiChannel));
        };
        bool held = false;
        for (auto* voice : voices)
            held = held || (chordPressure && matches (voice) && ! voice->isPlayingButReleased());
        for (auto* voice : voices)
            if (matches (voice) && ! (held && voice->isPlayingButReleased()))
                voice->aftertouchChanged (aftertouchValue);
    }

    void handleController (int midiChannel, int controllerNumber, int controllerValue) override
    {
        if (controllerNumber == 121)   // reset all controllers: the pressure too
        {
            const juce::ScopedLock sl (lock);
            channelPressure[(size_t) juce::jlimit (0, 16, midiChannel)] = 0.0f;
        }
        if (midiChannel == StepSequencer::midiChannel && controllerNumber == StepSequencer::slideSourceController)
        {
            const juce::ScopedLock sl (lock);
            slideSource = juce::jlimit (0, 127, controllerValue);   // for the next note-on only; the voices never see it
            return;
        }
        if (midiChannel == StepSequencer::midiChannel && controllerNumber == StepSequencer::slideController)
        {
            const juce::ScopedLock sl (lock);
            slideDown = controllerValue >= switchOnValue;
            numSlid = 0;        // each slide starts with every voice free to move
            slideSource = -1;
            if (! slideDown)
                swallowNoteOff = -1;   // a slide's MIDI ends with CC 68 = 0: nothing is left to swallow
        }
        juce::Synthesiser::handleController (midiChannel, controllerNumber, controllerValue);
    }

    /**
        HOLD switched off (audio thread, before the held note-offs are sent): the keys HOLD kept
        back are no longer down, so they leave the stack first. Otherwise letting go of the
        sounding note would step the voice back through every key HOLD kept, gliding as it went.
    */
    void forgetKey (int note) noexcept
    {
        const juce::ScopedLock sl (lock);
        removeKey (note);
    }

    /** CHORD (v1.16.2, audio thread, from the router before this block's MIDI is played): the
        next keyboard note-on for `note` glides from `from` instead of from the last key. */
    /** CHORD is on for this block (MidiRouter sets it): see handleAftertouch(). Audio thread. */
    void setChordPressure (bool on) noexcept { chordPressure = on; }

    void setGlideFromForNote (int note, int from) noexcept
    {
        const juce::ScopedLock sl (lock);
        chordGlideFrom[(size_t) (note & 0x7f)] = from;
    }

    /** Processor reset: the next keyboard note has nothing to glide from (audio thread). */
    void forgetLastKeyboardNote() noexcept
    {
        const juce::ScopedLock sl (lock);
        lastKeyboardNote = -1;
    }

protected:
    /** How many voices, from the first, new notes may use (LimitedSynthesiser's VOICES). A
        legato step stays within them too. */
    virtual int getVoiceLimit() const noexcept   { return getNumVoices(); }

private:
    bool chordPressure = false;   // CHORD on: see handleAftertouch()
    /** The most recently started voice holding a note on this channel with its key down
        (any note if `note` is -1), among the first getVoiceLimit() voices; with `skipSlid`, not
        one this slide has already moved. */
    juce::SynthesiserVoice* findHeldVoice (int midiChannel, int note, bool skipSlid = false) const noexcept
    {
        juce::SynthesiserVoice* found = nullptr;
        const int limit = juce::jlimit (1, juce::jmax (1, voices.size()), getVoiceLimit());
        for (int i = 0; i < juce::jmin (limit, voices.size()); ++i)
        {
            auto* voice = voices.getUnchecked (i);
            if (voice->getCurrentlyPlayingNote() < 0 || ! voice->isPlayingChannel (midiChannel) || ! voice->isKeyDown())
                continue;
            if (note >= 0 && voice->getCurrentlyPlayingNote() != note)
                continue;
            if (skipSlid && std::find (slidVoices.begin(), slidVoices.begin() + (std::ptrdiff_t) numSlid, voice)
                                != slidVoices.begin() + (std::ptrdiff_t) numSlid)
                continue;
            if (found == nullptr || found->wasStartedBefore (*voice))
                found = voice;
        }
        return found;
    }

    void markSlid (juce::SynthesiserVoice* voice) noexcept
    {
        if (voice != nullptr && numSlid < slidVoices.size())
            slidVoices[numSlid++] = voice;
    }

    /** Moves a sounding voice to a new note without restarting it (see NeonSynthVoice::prepareLegatoStep()). */
    void legatoStep (juce::SynthesiserVoice& voice, int midiChannel, int midiNoteNumber, float velocity)
    {
        // Every voice of this synth is a NeonSynthVoice (see the class comment).
        static_cast<NeonSynthVoice&> (voice).prepareLegatoStep();
        const auto sound = voice.getCurrentlyPlayingSound();   // startVoice() needs it; the ignored stop keeps it
        startVoice (&voice, sound.get(), midiChannel, midiNoteNumber, velocity);
    }

    void pushKey (int note) noexcept
    {
        removeKey (note);
        if (numKeysDown == (int) keysDown.size())   // full: forget the oldest
            removeKeyAt (0);
        keysDown[(size_t) numKeysDown++] = note;
    }

    void removeKey (int note) noexcept
    {
        for (int i = 0; i < numKeysDown; ++i)
        {
            if (keysDown[(size_t) i] == note)
            {
                removeKeyAt (i);
                return;
            }
        }
    }

    void removeKeyAt (int index) noexcept
    {
        for (int j = index + 1; j < numKeysDown; ++j)
            keysDown[(size_t) (j - 1)] = keysDown[(size_t) j];
        --numKeysDown;
    }

    bool monoLegato = false;
    static constexpr int switchOnValue = 64;    // a switch controller (CC 64..69) is on from 64 up (MIDI's rule)
    static constexpr size_t maxKeysDown = 16;   // keys remembered for mono legato; a 17th forgets the oldest
    std::array<int, maxKeysDown> keysDown {};   // keyboard keys down, most recent last
    int numKeysDown = 0;
    int lastKeyboardNote = -1;   // the keyboard note played last, for GLIDE (-1 = none yet)
    std::array<int, 128> chordGlideFrom = makeNoGlides();   // CHORD: a note's glide source, -1 = the last key
    int slideSource = -1;                                   // CHORD STEPS: the pitch the next slide note moves, -1 = the most recent
    std::array<juce::SynthesiserVoice*, 16> slidVoices {};  // the voices this slide has moved (each moves once)
    size_t numSlid = 0;
    std::array<float, 17> channelPressure {};               // the last channel pressure per channel (1-16), 0..1
    static std::array<int, 128> makeNoGlides() noexcept     { std::array<int, 128> a {}; a.fill (-1); return a; }
    bool slideDown = false;            // CC 68 is down on channel 16: a note-on now is a slide
    int swallowNoteOff = -1;           // a same-pitch slide's old note-off, to be ignored
};
