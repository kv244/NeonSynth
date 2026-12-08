// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_core/juce_core.h>

// v1.17.2: CHOP's settings on their own (they were at the top of Chop.h, which includes this), so
// the session, the presets and the processor can hold CHOP's depths without the per-sample CHOP.

/**
    CHOP's settings, shared by every voice; read once per block.

    Depths: each of the 16 steps has a depth from 0 (open) to 15 (fully chopped),
    four bits each in one 64-bit word, so the whole pattern still travels to the audio thread
    in one lock-free atomic. A step plays at 1 - Overtone x depth / 15. Depths 0 and 15 are
    v1.12's off and on steps, computed exactly as before.
*/
struct ChopSettings
{
    using Depths = juce::uint64;

    static constexpr int stepsPerPattern = 16;   ///< CHOP's steps per cycle (per Comb repeat); Chop's until v1.17.2

    static constexpr int maxDepth = 15;   ///< fully chopped; a step's depth is 0..maxDepth

    /** Every second step chopped (steps 1, 3 .. 15): the pattern a new session starts with (v1.6.0 plan). */
    static constexpr juce::uint16 defaultPattern = 0xAAAA;
    /** Comb's range ends here (as the parameter's does): 16 x 32 segments per cycle at most. */
    static constexpr int maxComb = 32;
    /** Overtone's top, 200%: a chopped step phase-inverted at full level. */
    static constexpr float maxOvertone = 2.0f;

    /** Step k's depth, 0..15. */
    static constexpr int depthOf (Depths d, int k) noexcept   { return (int) ((d >> (4 * (k & 15))) & 15u); }

    /** The same depths with step k set to `depth` (clamped to 0..15). */
    static constexpr Depths withDepth (Depths d, int k, int depth) noexcept
    {
        const int shift = 4 * (k & 15);
        const auto clamped = (Depths) (depth < 0 ? 0 : (depth > maxDepth ? maxDepth : depth));
        return (d & ~((Depths) 15u << shift)) | (clamped << shift);
    }

    /** An on/off pattern (v1.12 and earlier, bit k = step k chopped) as depths 15 and 0. */
    static constexpr Depths fromPattern (juce::uint16 pattern) noexcept
    {
        Depths d = 0;
        for (int k = 0; k < 16; ++k)
            if (((pattern >> k) & 1u) != 0)
                d |= (Depths) maxDepth << (4 * k);
        return d;
    }

    /** The nearest on/off pattern: a step is on at depth 8 or more (what v1.12 can play). */
    static constexpr juce::uint16 toPattern (Depths d) noexcept
    {
        juce::uint16 pattern = 0;
        for (int k = 0; k < 16; ++k)
            if (depthOf (d, k) >= 8)
                pattern = (juce::uint16) (pattern | (1u << k));
        return pattern;
    }

    /** True if every step is 0 or 15, so the on/off pattern says it all. */
    static constexpr bool isOnOff (Depths d) noexcept
    {
        for (int k = 0; k < 16; ++k)
            if (const int depth = depthOf (d, k); depth != 0 && depth != maxDepth)
                return false;
        return true;
    }

    /** defaultPattern as depths: steps 2, 4 .. 16 (bits 1, 3 .. 15) at 15 (checked below). */
    static constexpr Depths defaultDepths = 0xF0F0F0F0F0F0F0F0ull;

    Depths depths  = defaultDepths;  ///< step k's depth in bits 4k..4k+3; default every second step chopped
    int   comb     = 1;              ///< the pattern repeats this many times per cycle (1..32)
    float overtone = 0.0f;           ///< 0..2: a fully chopped step is scaled by 1 - overtone (0 = no chop)
};

static_assert (ChopSettings::defaultDepths == ChopSettings::fromPattern (ChopSettings::defaultPattern));
static_assert (ChopSettings::toPattern (ChopSettings::defaultDepths) == ChopSettings::defaultPattern);
