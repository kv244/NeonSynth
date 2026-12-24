// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <memory>

/**
    v1.18.4, Standalone only: draws the cells of Lattice.dat in a window of their own.
    The editor of a plug-in never creates one. Message thread only.
*/
class Lattice
{
public:
    explicit Lattice (juce::Component& centre);
    ~Lattice();

    /** The editor offers it every key first. True if the key was used. */
    bool take (const juce::KeyPress& key);

    /** The window once it has been made, or nullptr; for the tests. */
    juce::Component* getWindow() const noexcept;

private:
    class Frame;
    juce::Component& origin;
    std::unique_ptr<Frame> frame;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Lattice)
};
