// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

/** The three AT routes as set by the parameters (v1.16.2). Each 0 leaves the voice exactly as
    v1.16.1 rendered it: no term is added and nothing is multiplied. */
struct AftertouchSettings
{
    static constexpr float maxCutoffOctaves = 5.0f;     // AT -> CUTOFF, -5..+5 octaves at full pressure
    static constexpr float maxVibratoCents  = 100.0f;   // AT -> VIBRATO, 0..100 cents at full pressure

    float cutoffOctaves  = 0.0f;   // -5..+5
    float ampDepth       = 0.0f;   // 0..1: 1 = silent without pressure, the note's own level at full pressure
    float vibratoCents   = 0.0f;   // 0..100

    bool any() const noexcept   { return cutoffOctaves != 0.0f || ampDepth != 0.0f || vibratoCents != 0.0f; }
};

/**
    One voice's aftertouch: the pressure on its own key, as the voice hears it, and what the
    three routes make of it (v1.16.2, "so notes can swell by hand as on a CS-80").

    The pressure is the larger of the channel pressure (one value for the whole keyboard) and
    the polyphonic aftertouch on the voice's own key, where the keyboard sends it; 0..1. It
    glides over 20 ms like the mod wheel, so a pressure sensor's 7-bit steps don't zipper.

    Header-only: step() and the route values are read once per sample in the voice's loop.
    Audio thread only (the synth's MIDI callbacks and the render loop).
*/
class Aftertouch
{
public:
    static constexpr double glideSeconds = 0.02;   // as the mod wheel (Modulation::depthGlideSeconds)

    void prepare (double sampleRate) noexcept
    {
        pressure.reset (sampleRate, glideSeconds);
        pressure.setCurrentAndTargetValue (0.0f);
        ampDepth.reset (sampleRate, glideSeconds);
        ampDepth.setCurrentAndTargetValue (settings.ampDepth);
    }

    void set (const AftertouchSettings& s) noexcept
    {
        settings.cutoffOctaves = juce::jlimit (-AftertouchSettings::maxCutoffOctaves, AftertouchSettings::maxCutoffOctaves, s.cutoffOctaves);
        settings.ampDepth      = juce::jlimit (0.0f, 1.0f, s.ampDepth);
        settings.vibratoCents  = juce::jlimit (0.0f, AftertouchSettings::maxVibratoCents, s.vibratoCents);
        ampDepth.setTargetValue (settings.ampDepth);   // glides: a jump in level would click (v1.18.3)
    }

    /** A new note: the key's own pressure starts at 0, the channel's is whatever it is now
        (the synth remembers it), and the glide starts there rather than from the last note. */
    void startNote (float channelPressureNow) noexcept
    {
        channel = juce::jlimit (0.0f, 1.0f, channelPressureNow);
        poly = 0.0f;
        pressure.setCurrentAndTargetValue (juce::jmax (channel, poly));
        ampDepth.setCurrentAndTargetValue (settings.ampDepth);
    }

    void setChannelPressure (int value) noexcept   { channel = (float) juce::jlimit (0, 127, value) / 127.0f; retarget(); }
    void setPolyPressure (int value) noexcept      { poly    = (float) juce::jlimit (0, 127, value) / 127.0f; retarget(); }

    /** True if any route is on: only then does the voice read the pressure at all. */
    bool active() const noexcept          { return settings.any() || ampDepth.isSmoothing(); }
    bool cutoffActive() const noexcept    { return settings.cutoffOctaves != 0.0f; }
    bool ampActive() const noexcept       { return settings.ampDepth != 0.0f || ampDepth.isSmoothing(); }
    bool vibratoActive() const noexcept   { return settings.vibratoCents != 0.0f; }

    /** True while the pressure glides and a route hears it, or AT -> AMP's depth glides: the voice renders its gliding version. */
    bool moving() const noexcept          { return ampDepth.isSmoothing() || (active() && pressure.isSmoothing()); }

    /** One sample along the glides of the pressure and AT -> AMP's depth. */
    void step() noexcept
    {
        if (pressure.isSmoothing())
            pressure.getNextValue();
        if (ampDepth.isSmoothing())
            ampDepth.getNextValue();
    }

    float value() const noexcept          { return pressure.getCurrentValue(); }

    // @code atCutoff=settings.cutoffOctaves
    /** AT -> CUTOFF: octaves added to the cutoff now. */
    float cutoffOctaves() const noexcept  { return settings.cutoffOctaves * value(); }
    // @end

    // @code atAmp=ampDepth.getCurrentValue()
    /** AT -> AMP: the swell, 1 - depth x (1 - pressure). Never above 1, so pressure brings a
        note up to its own level and no further; at depth 1 a note without pressure is silent. */
    float gain() const noexcept           { return 1.0f - ampDepth.getCurrentValue() * (1.0f - value()); }
    // @end

    // @code atVibrato=settings.vibratoCents
    /** AT -> VIBRATO: the pitch ratio for the shared vibrato's sine value now (-1..1). */
    float vibratoRatio (float sine) const noexcept
    {
        return std::exp2 (settings.vibratoCents * value() * sine / 1200.0f);
    }
    // @end

private:
    void retarget() noexcept              { pressure.setTargetValue (juce::jmax (channel, poly)); }

    AftertouchSettings settings;
    float channel = 0.0f, poly = 0.0f;
    juce::SmoothedValue<float> pressure { 0.0f }, ampDepth { 0.0f };
};
