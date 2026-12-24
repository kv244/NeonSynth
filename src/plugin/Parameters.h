// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    The host parameters (moved out of NeonSynthProcessor). createParameterLayout()
    defines them, in the order they have always had: hosts and saved sessions find a parameter
    by its ID, and automation by its index, so a new one is only ever appended (tests/
    parameter-layout.txt and ParameterLayoutTests hold the list). The fields are typed pointers
    into the processor's APVTS, looked up once when the processor is built, so the audio thread
    reads a value without a lookup by name.
*/
struct Parameters
{
    /** Looks every parameter up in `state`, which was built from createParameterLayout(). */
    explicit Parameters (juce::AudioProcessorValueTreeState& state);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioParameterChoice* waveform      = nullptr;
    juce::AudioParameterFloat*  cutoff        = nullptr;
    juce::AudioParameterBool*   filterEnabled = nullptr;
    juce::AudioParameterFloat*  attack        = nullptr;
    juce::AudioParameterFloat*  decay         = nullptr;
    juce::AudioParameterFloat*  sustain       = nullptr;
    juce::AudioParameterFloat*  release       = nullptr;
    juce::AudioParameterFloat*  gain          = nullptr;
    juce::AudioParameterFloat*  width         = nullptr;

    juce::AudioParameterBool*   seqOn         = nullptr;
    juce::AudioParameterBool*   seqSync       = nullptr;
    juce::AudioParameterFloat*  seqTempo      = nullptr;
    juce::AudioParameterChoice* seqRate       = nullptr;
    juce::AudioParameterFloat*  seqSwing      = nullptr;
    juce::AudioParameterFloat*  seqGate       = nullptr;
    juce::AudioParameterChoice* seqMode       = nullptr;

    juce::AudioParameterChoice* source        = nullptr;
    juce::AudioParameterInt*    smpRoot       = nullptr;
    juce::AudioParameterFloat*  smpStart      = nullptr;
    juce::AudioParameterChoice* smpLoop       = nullptr;
    juce::AudioParameterFloat*  smpLoopStart  = nullptr;
    juce::AudioParameterFloat*  smpLoopEnd    = nullptr;
    juce::AudioParameterFloat*  smpXfade      = nullptr;

    juce::AudioParameterFloat*  grPos         = nullptr;
    juce::AudioParameterFloat*  grScan        = nullptr;
    juce::AudioParameterFloat*  grSize        = nullptr;
    juce::AudioParameterFloat*  grDensity     = nullptr;
    juce::AudioParameterFloat*  grSpray       = nullptr;
    juce::AudioParameterFloat*  grJitter      = nullptr;
    juce::AudioParameterFloat*  chopOvertone  = nullptr;
    juce::AudioParameterInt*    chopComb      = nullptr;
    juce::AudioParameterFloat*  noiseLevel    = nullptr;
    juce::AudioParameterFloat*  foldDrive     = nullptr;
    juce::AudioParameterFloat*  foldMix       = nullptr;
    juce::AudioParameterChoice* filterMode    = nullptr;
    juce::AudioParameterFloat*  filterRes     = nullptr;
    juce::AudioParameterFloat*  filterDrive   = nullptr;
    juce::AudioParameterFloat*  filterEnvAmt  = nullptr;
    juce::AudioParameterFloat*  filterAttack  = nullptr;
    juce::AudioParameterFloat*  filterDecay   = nullptr;
    juce::AudioParameterFloat*  filterSustain = nullptr;
    juce::AudioParameterFloat*  filterRelease = nullptr;
    juce::AudioParameterFloat*  filterVel     = nullptr;
    juce::AudioParameterChoice* lfoShape      = nullptr;
    juce::AudioParameterFloat*  lfoRate       = nullptr;
    juce::AudioParameterBool*   lfoSync       = nullptr;
    juce::AudioParameterChoice* lfoDivision   = nullptr;
    juce::AudioParameterFloat*  lfoPitch      = nullptr;
    juce::AudioParameterFloat*  lfoCutoff     = nullptr;
    juce::AudioParameterFloat*  lfoAmp        = nullptr;
    juce::AudioParameterInt*    bendRange     = nullptr;
    juce::AudioParameterFloat*  vibrato       = nullptr;
    juce::AudioParameterInt*    voiceCount    = nullptr;

    // Playing (hold, glide, legato) and the sequencer's pattern length and scale lock.
    juce::AudioParameterBool*   hold          = nullptr;
    juce::AudioParameterFloat*  glide         = nullptr;
    juce::AudioParameterBool*   legato        = nullptr;
    juce::AudioParameterInt*    seqLength     = nullptr;
    juce::AudioParameterChoice* seqKey        = nullptr;
    juce::AudioParameterChoice* seqScale      = nullptr;

    // v1.12.0 "Fourier": NAIVE, CUSTOM and the number of harmonics CUSTOM plays.
    juce::AudioParameterBool*   naive         = nullptr;
    juce::AudioParameterBool*   custom        = nullptr;
    juce::AudioParameterInt*    harmonics     = nullptr;

    // The ring modulator and FM (RingFm.h), on the SOURCE panel's RING tab.
    juce::AudioParameterFloat*  ringRatio     = nullptr;
    juce::AudioParameterFloat*  ringHz        = nullptr;
    juce::AudioParameterBool*   ringTrack     = nullptr;
    juce::AudioParameterFloat*  ringMix       = nullptr;
    juce::AudioParameterFloat*  fmIndex       = nullptr;
    // The Volterra CHARACTER stage on the summed voices (dsp/Volterra.h).
    juce::AudioParameterChoice* characterType = nullptr;
    juce::AudioParameterFloat*  characterMix  = nullptr;
    // v1.14.0 "Feedback": the per-voice feedback routes (dsp/Feedback.h), on the FEEDBACK page.
    juce::AudioParameterFloat*  fbPitch       = nullptr;   // %, -100..100: the filter output to the oscillator's phase
    juce::AudioParameterFloat*  fbFold        = nullptr;   // %, -100..100: to the fold's drive
    juce::AudioParameterFloat*  fbDelay       = nullptr;   // %, -98..98: round a tuned delay to the filter's input
    juce::AudioParameterFloat*  fbTune        = nullptr;   // the delay as a multiple of the note's period, 0.25..4
    // v1.15.0 "Space": the chorus and echo on the FX page (dsp/Chorus.h, dsp/Echo.h) and the
    // pitch envelope on the ENVELOPE panel's PITCH tab (dsp/PitchEnvelope.h).
    juce::AudioParameterFloat*  chorusRate    = nullptr;   // Hz, 0.05..5
    juce::AudioParameterFloat*  chorusDepth   = nullptr;   // %
    juce::AudioParameterFloat*  chorusMix     = nullptr;   // %: 0 skips the chorus
    juce::AudioParameterBool*   echoSync      = nullptr;   // TIME from the tempo's divisions
    juce::AudioParameterChoice* echoDivision  = nullptr;   // index into Echo::divisionBeats
    juce::AudioParameterFloat*  echoTime      = nullptr;   // ms, 1..2000, with SYNC off
    juce::AudioParameterFloat*  echoFeedback  = nullptr;   // %, 0..95
    juce::AudioParameterFloat*  echoTone      = nullptr;   // Hz, 500..20000: the loop's low-pass
    juce::AudioParameterBool*   echoPingPong  = nullptr;
    juce::AudioParameterFloat*  echoMix       = nullptr;   // %: 0 skips the echo
    juce::AudioParameterFloat*  pitchEnvAmount = nullptr;  // semitones, -48..48: 0 skips it
    juce::AudioParameterFloat*  pitchEnvDecay  = nullptr;  // ms, 1..5000

    // v1.15.1: the reverb on the FX page (dsp/Reverb.h), last in the effects chain.
    juce::AudioParameterFloat*  reverbSize     = nullptr;  // %, 0..100: the room's length and decay
    juce::AudioParameterFloat*  reverbDamping  = nullptr;  // %, 0..100: how much sooner the highs die
    juce::AudioParameterFloat*  reverbMix      = nullptr;  // %, 0..100: 0 skips the reverb

    // v1.16.1 "Velocity": how a note's velocity moves the sound (NeonSynthVoice::applyVelocity).
    juce::AudioParameterFloat*  ampVel         = nullptr;  // %, 0..100: VEL -> AMP; 100 = v1.15's loudness
    juce::AudioParameterFloat*  fmVel          = nullptr;  // radians at full velocity, -10..10: VEL -> FM INDEX
    juce::AudioParameterFloat*  foldVel        = nullptr;  // -9..9: VEL -> FOLD DRIVE
    juce::AudioParameterFloat*  pitchVel       = nullptr;  // semitones at full velocity, -48..48: VEL -> PITCH AMOUNT
    juce::AudioParameterFloat*  feedbackVel    = nullptr;  // %, -100..100: VEL -> FEEDBACK, all three routes
    // v1.16.2: aftertouch on the MODULATION panel's TOUCH tab, and CHORD on the sequencer's pattern row.
    juce::AudioParameterFloat*  atCutoff       = nullptr;  // octaves at full pressure, -5..5: AT -> CUTOFF
    juce::AudioParameterFloat*  atAmp          = nullptr;  // %, 0..100: AT -> AMP, the swell
    juce::AudioParameterFloat*  atVibrato      = nullptr;  // cents at full pressure, 0..100: AT -> VIBRATO
    juce::AudioParameterChoice* chord          = nullptr;  // Chord::Type; Off = one key, one note
    // v1.16.5 "Movement": the GRAIN page and LFO FEEDBACK.
    juce::AudioParameterFloat*  grSizeSpread   = nullptr;  // %, 0..100: each grain's size within SIZE +- this share
    juce::AudioParameterFloat*  grPanSpread    = nullptr;  // %, 0..100: each grain's own constant-power pan
    juce::AudioParameterBool*   grFreeze       = nullptr;  // holds the scan head; POSITION still scrubs
    juce::AudioParameterBool*   grScanSync     = nullptr;  // SCAN's size picks a division, its sign the direction
    juce::AudioParameterFloat*  lfoFeedback    = nullptr;  // %, -100..100: LFO -> FEEDBACK, all three routes
    juce::AudioParameterBool*   chordSteps     = nullptr;  // v1.17.0: CHORD also on the sequencer's steps and the step keys
    juce::AudioParameterChoice* arp            = nullptr;  // v1.18.3: Arpeggiator::Order; Off = the steps play their own notes
    juce::AudioParameterInt*    arpOct         = nullptr;  // 1..4: the octaves the arp repeats the held notes over

private:
    /** The parameter with this ID as its own type; stops the program if there is none (see the .cpp). */
    template <typename ParamType>
    static ParamType* getTypedParameter (juce::AudioProcessorValueTreeState& state, const char* id);
};
