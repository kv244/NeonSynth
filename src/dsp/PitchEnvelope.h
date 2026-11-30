// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once

/**
    @file PitchEnvelope.h

    v1.15.0 "Space": the per-voice pitch envelope, decay-only. Each note starts AMOUNT semitones
    away from its pitch and falls back exponentially, offset(t) = AMOUNT x exp(-t / tau) with
    tau = DECAY / ln 1000 (60 dB down when DECAY has passed). A new note restarts it; a legato
    slide does not. It multiplies the voice's pitch ratio (with glide, bend and vibrato), so it
    acts on all four sources. AMOUNT 0 skips it: the voice renders as in v1.14.

    (P0 interface; agent H fills in the envelope and the voice's use of it.)
*/
struct PitchEnvelopeSettings
{
    float amountSemitones = 0.0f;   // PITCH AMOUNT, -48..48: 0 skips it
    float decaySeconds    = 0.1f;   // PITCH DECAY, 0.001..5 s

    static constexpr float maxAmountSemitones = 48.0f;
    static constexpr float minDecaySeconds = 0.001f, maxDecaySeconds = 5.0f;
};
