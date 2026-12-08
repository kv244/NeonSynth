// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once

/**
    What the processor's header and the editor know about a voice without including the voice
    (v1.17.2, the include firewall): NeonSynthVoice.h and the DSP headers it includes are seen
    only by the files that render, so editing a DSP header no longer rebuilds the editor.
    NeonSynthVoice takes these over under its own names (NeonSynthVoice::Source,
    NeonSynthVoice::panCentreNote, NeonSynthVoice::Telemetry::maxShownGrains).
*/
namespace VoiceInfo
{
    /** Where a note's sound comes from (the Source parameter's order). */
    enum class Source { oscillator = 0, sample = 1, granular = 2, random = 3 };

    /** Pan by pitch: C4 (note 60) in the centre, the edges two octaves either side. */
    inline constexpr int   panCentreNote = 60;
    inline constexpr float panSpreadSemitones = 24.0f;

    /** How many of a voice's sounding grains its telemetry shows. */
    inline constexpr int maxShownGrains = 8;

    /** The Random source's levels per cycle (RandomStepOscillator::numSteps; NeonSynthVoice.cpp checks they agree). */
    inline constexpr int randomSteps = 16;
}
