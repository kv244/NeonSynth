// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "dsp/VoiceEnvelope.h"
#include "dsp/Sculpt.h"
#include "dsp/SampleReader.h"
#include "dsp/GrainCloud.h"
#include "dsp/ChopSettings.h"
#include "dsp/Wavetable.h"
#include "dsp/RingFm.h"
#include "dsp/Feedback.h"
#include "dsp/PitchEnvelope.h"
#include "dsp/Aftertouch.h"
#include "plugin/VoiceInfo.h"

/** NeonSynthVoice::Params: the parameter snapshot every voice reads once per block on the audio
    thread (NeonSynthProcessor::processBlock fills it). Moved out of NeonSynthVoice.h in v1.18.0
    to keep that file under the 50 KB limit; unchanged. */
struct VoiceParams
{
    /** The cutoff before the parameters arrive (the Cutoff parameter's default). */
    static constexpr float defaultCutoffHz = 2000.0f;

    using Source = VoiceInfo::Source;

    int   waveform = 0;            // PolyBlepOscillator::Waveform: 0 Sine, 1 Square, 2 Triangle, 3 Sawtooth
    float cutoffHz = defaultCutoffHz;
    bool  filterOn = true;

    // Filter character; the defaults are the v1.7.1 filter.
    int   filterMode = 0;          // CytomicSvf::Mode: 0 Low-pass, 1 High-pass, 2 Band-pass, 3 Notch
    float filterResonance = 0.0f;  // 0..1
    float filterDrive = 0.0f;      // 0..1

    // Filter envelope and velocity, in octaves added to the cutoff; 0 = none.
    float filterEnvOctaves = 0.0f;           // -5..+5, at the envelope's peak
    VoiceEnvelope::Parameters filterEnv { 0.01f, 0.3f, 0.5f, 0.3f };
    float filterVelOctaves = 0.0f;           // 0..+4, at full velocity

    float width = 0.0f;            // stereo width, 0 = mono .. 1 = full spread
    juce::ADSR::Parameters adsr;

    Source source = Source::oscillator;       // latched at each note-on
    const SampleData* sample = nullptr;       // this block's sample (SampleSlot::beginBlock)
    SampleReader::Settings sampleSettings;    // latched at each note-on
    GrainCloud::Settings grainSettings;       // live: applies to the next grains
    GrainCloud::Clock grainClock;             // v1.16.5 SCAN SYNC's tempo and song position
    ChopSettings chop;                        // Oscillator and Random; pattern and Comb take effect at a cycle boundary
    SculptSettings sculpt;                    // Oscillator and Random: Noise, then Fold

    float glideSeconds = 0.0f;                // GLIDE: time to slide to a new note; 0 = jump

    // v1.12.0 "Fourier" (Oscillator source; NAIVE also Random and CHOP). Both off = v1.11's path.
    bool  naive = false;                      // NAIVE: no band-limiting, so harmonics above Nyquist alias
    bool  custom = false;                     // CUSTOM: the wavetable wave instead of `waveform`
    int   harmonics = HarmonicSpectrum::numHarmonics;   // CUSTOM: how many of the 32 play
    const WavetableSet* wavetables = nullptr; // CUSTOM: this block's tables (FourierState::acquireForAudio)

    // The ring modulator (every source) and FM (Oscillator and Random). MIX 0 and
    // INDEX 0 skip both: the voice then runs v1.12's code.
    RingFmSettings ringFm;

    // v1.14.0 "Feedback": the filter's output back to the pitch, the fold and a tuned
    // delay (Feedback.h). All three at 0 skip the stage: the voice then runs v1.13's code.
    FeedbackSettings feedback;
    PitchEnvelopeSettings pitchEnv;   // AMOUNT 0 skips it

    // v1.16.1 "Velocity": how much each note's velocity moves the sound. The sensitivity
    // scales the loudness, the others add their amount at full velocity to the knob's value
    // (applyVelocity()). Each 0 (1 for the sensitivity: v1.15's loudness) leaves v1.15's code.
    float ampVelSensitivity = 1.0f;   // 0..1: 0 makes every note equally loud
    float fmVelIndex = 0.0f;          // radians at full velocity, -10..10: FM INDEX
    float foldVelDrive = 0.0f;        // -9..9: FOLD DRIVE
    float pitchVelSemitones = 0.0f;   // -48..48: PITCH AMOUNT
    float feedbackVel = 0.0f;         // -1..1: scales the three feedback routes by 1 + this x velocity

    AftertouchSettings aftertouch;    // v1.16.2: AT -> CUTOFF, AMP, VIBRATO; all 0 skip it
};
