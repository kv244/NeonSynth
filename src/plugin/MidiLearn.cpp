// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "plugin/MidiLearn.h"

namespace
{
    // Controllers never learnt, because they already mean something: bank select (0 and 32),
    // which comes with program changes; the mod wheel (1 and 33), which plays the vibrato; and
    // the pedals (64 to 69: sustain, portamento, sostenuto, soft, legato, hold 2), which the
    // synth and the sequencer's SLIDE (CC 68) read.
    bool isLearnable (int controller) noexcept
    {
        return controller != 0 && controller != 32 && controller != 1 && controller != 33
            && (controller < 64 || controller > 69);
    }

    // A relative encoder sends steps near 64 (64 + n) or near 0 (n, and 128 - n going down);
    // these are the widest steps taken as such, for fast turns.
    constexpr int maxRelativeStep = 7;

    constexpr float stepSize = 1.0f / 127.0f;   // one relative step moves the control as one absolute value
}

MidiLearn::MidiLearn (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& state)
    : processor (p), apvts (state)
{
    clearTables();
    apvts.state.addListener (this);
}

MidiLearn::~MidiLearn()
{
    apvts.state.removeListener (this);
}

juce::File MidiLearn::defaultFileLocation()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("NeonSynth").getChildFile ("MIDI learn.txt");
}

void MidiLearn::setDefaultFile (const juce::File& file)
{
    defaultFile = file;
    // A new instance with no mapping of its own starts from the last one made.
    if (defaultFile != juce::File() && defaultFile.existsAsFile()
        && apvts.state.getProperty (stateId).toString().isEmpty())
    {
        fromText (defaultFile.loadFileAsString().substring (0, 4096));
        writeToState();
    }
}

void MidiLearn::clearTables() noexcept
{
    for (int c = 0; c < numControllers; ++c)
    {
        parameterFor[(size_t) c].store (-1, std::memory_order_relaxed);
        modeFor[(size_t) c].store ((int) Mode::unknown, std::memory_order_relaxed);
        lastValue[(size_t) c].store (-1, std::memory_order_relaxed);
    }
}

//==============================================================================
void MidiLearn::process (const juce::MidiBuffer& midi) noexcept
{
    for (const auto event : midi)
    {
        if (event.numBytes != 3 || (event.data[0] & 0xf0) != 0xb0)
            continue;

        const int controller = event.data[1] & 0x7f;
        const int value      = event.data[2] & 0x7f;
        if (controller >= numControllers || ! isLearnable (controller))
            continue;

        if (const int target = armed.load (std::memory_order_relaxed); target >= 0)
        {
            // LEARN: this CC now drives the armed parameter, and nothing else does.
            for (auto& p : parameterFor)
                if (p.load (std::memory_order_relaxed) == target)
                    p.store (-1, std::memory_order_relaxed);
            modeFor[(size_t) controller].store ((int) Mode::unknown, std::memory_order_relaxed);
            lastValue[(size_t) controller].store (value, std::memory_order_relaxed);   // the gesture's first message
            parameterFor[(size_t) controller].store (target, std::memory_order_relaxed);
            armed.store (-1, std::memory_order_relaxed);
            changeCount.fetch_add (1, std::memory_order_relaxed);
            continue;
        }

        apply (controller, value);
    }
}

void MidiLearn::apply (int controller, int value) noexcept
{
    const int index = parameterFor[(size_t) controller].load (std::memory_order_relaxed);
    const auto& params = processor.getParameters();
    if (index < 0 || index >= params.size())
        return;

    auto mode = (Mode) modeFor[(size_t) controller].load (std::memory_order_relaxed);
    if (mode == Mode::unknown)
    {
        const int previous = lastValue[(size_t) controller].exchange (value, std::memory_order_relaxed);
        if (previous < 0)
            return;   // the first message: it can't tell absolute from relative yet

        // An absolute control sends only when its value changes, so the same value twice is an
        // encoder sending steps.
        if (previous == value && std::abs (value - 64) <= maxRelativeStep && value != 64)
            mode = Mode::relativeOffset;
        else if (previous == value && (value <= maxRelativeStep || value >= 128 - maxRelativeStep) && value != 0)
            mode = Mode::relativeTwosComplement;
        else
            mode = Mode::absolute;
        modeFor[(size_t) controller].store ((int) mode, std::memory_order_relaxed);
        changeCount.fetch_add (1, std::memory_order_relaxed);   // the mode is saved with the mapping
    }

    auto* param = params.getUnchecked (index);
    float normalised;
    switch (mode)
    {
        case Mode::relativeOffset:
            normalised = param->getValue() + (float) (value - 64) * stepSize;
            break;
        case Mode::relativeTwosComplement:
            normalised = param->getValue() + (float) (value < 64 ? value : value - 128) * stepSize;
            break;
        case Mode::absolute:
        case Mode::unknown:
        default:
            normalised = (float) value / 127.0f;
            break;
    }
    param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
    lastMoved.store (index, std::memory_order_relaxed);
    moveCount.fetch_add (1, std::memory_order_relaxed);
}

//==============================================================================
void MidiLearn::arm (int parameterIndex) noexcept
{
    if (parameterIndex >= 0 && parameterIndex < processor.getParameters().size())
        armed.store (parameterIndex, std::memory_order_relaxed);
}

int MidiLearn::getController (int parameterIndex) const noexcept
{
    for (int c = 0; c < numControllers; ++c)
        if (parameterFor[(size_t) c].load (std::memory_order_relaxed) == parameterIndex)
            return c;
    return -1;
}

void MidiLearn::forget (int parameterIndex)
{
    for (auto& p : parameterFor)
        if (p.load (std::memory_order_relaxed) == parameterIndex)
            p.store (-1, std::memory_order_relaxed);
    if (armed.load (std::memory_order_relaxed) == parameterIndex)
        cancel();
    changeCount.fetch_add (1, std::memory_order_relaxed);
    syncToState();
}

void MidiLearn::forgetAll()
{
    clearTables();
    cancel();
    changeCount.fetch_add (1, std::memory_order_relaxed);
    syncToState();
}

const std::array<MidiLearn::Assignment, 12>& MidiLearn::miniLab3Map() noexcept
{
    // Arturia's factory CCs for the MiniLab 3 (faders 1-4, then knobs 1-8). If a unit was set up
    // otherwise in MIDI Control Center, LEARN each control instead.
    static const std::array<Assignment, 12> map { {
        { 82, "attack" },    { 83, "decay" },    { 85, "sustain" },     { 17, "release" },
        { 74, "cutoff" },    { 71, "filterRes" }, { 76, "filterEnvAmt" }, { 77, "filterDrive" },
        { 93, "lfoRate" },   { 18, "lfoCutoff" }, { 19, "glide" },        { 16, "width" },
    } };
    return map;
}

void MidiLearn::loadMiniLab3Map()
{
    clearTables();
    for (const auto& a : miniLab3Map())
        if (const int index = indexOf (a.parameterId); index >= 0)
            parameterFor[(size_t) a.controller].store (index, std::memory_order_relaxed);
    changeCount.fetch_add (1, std::memory_order_relaxed);
    syncToState();
}

int MidiLearn::indexOf (const juce::String& parameterId) const
{
    const auto& params = processor.getParameters();
    for (int i = 0; i < params.size(); ++i)
        if (const auto* p = dynamic_cast<const juce::AudioProcessorParameterWithID*> (params.getUnchecked (i)); p != nullptr && p->paramID == parameterId)
            return i;
    return -1;
}

//==============================================================================
juce::String MidiLearn::toText() const
{
    juce::StringArray entries;
    const auto& params = processor.getParameters();
    for (int c = 0; c < numControllers; ++c)
    {
        const int index = parameterFor[(size_t) c].load (std::memory_order_relaxed);
        if (index < 0 || index >= params.size())
            continue;
        if (const auto* p = dynamic_cast<const juce::AudioProcessorParameterWithID*> (params.getUnchecked (index)))
            entries.add (juce::String (c) + ":" + p->paramID + ":" + juce::String (modeFor[(size_t) c].load (std::memory_order_relaxed)));
    }
    return entries.joinIntoString (";");
}

void MidiLearn::fromText (const juce::String& text)
{
    // Anything malformed (a hand-edited session, an unknown parameter) is skipped, not trusted.
    clearTables();
    for (const auto& entry : juce::StringArray::fromTokens (text, ";", ""))
    {
        const auto parts = juce::StringArray::fromTokens (entry, ":", "");
        if (parts.size() != 3 || ! parts[0].containsOnly ("0123456789") || ! parts[2].containsOnly ("0123456789"))
            continue;
        const int controller = parts[0].getIntValue();
        const int mode = parts[2].getIntValue();
        const int index = indexOf (parts[1]);
        if (controller < 0 || controller >= numControllers || ! isLearnable (controller) || index < 0
            || mode < (int) Mode::unknown || mode > (int) Mode::relativeTwosComplement)
            continue;
        for (auto& p : parameterFor)   // one CC per parameter: the last entry wins
            if (p.load (std::memory_order_relaxed) == index)
                p.store (-1, std::memory_order_relaxed);
        parameterFor[(size_t) controller].store (index, std::memory_order_relaxed);
        modeFor[(size_t) controller].store (mode, std::memory_order_relaxed);
    }
    changeCount.fetch_add (1, std::memory_order_relaxed);
}

void MidiLearn::syncToState()
{
    const int now = changeCount.load (std::memory_order_relaxed);
    if (now == syncedCount)
        return;
    writeToState();

    if (defaultFile != juce::File())
    {
        defaultFile.getParentDirectory().createDirectory();
        defaultFile.replaceWithText (toText());
    }
}

void MidiLearn::writeToState()
{
    const juce::ScopedValueSetter<bool> guard (writing, true);
    apvts.state.setProperty (stateId, toText(), nullptr);
    syncedCount = changeCount.load (std::memory_order_relaxed);
}

void MidiLearn::readFromState()
{
    if (writing)
        return;
    fromText (apvts.state.getProperty (stateId).toString());
    syncedCount = changeCount.load (std::memory_order_relaxed);
}

void MidiLearn::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree == apvts.state && property == stateId)
        readFromState();
}

void MidiLearn::valueTreeRedirected (juce::ValueTree& tree)
{
    // A session was loaded (replaceState). A session without the property clears the mapping;
    // a preset load puts the current one back afterwards (PresetManager keeps view properties).
    if (tree == apvts.state)
        readFromState();
}
