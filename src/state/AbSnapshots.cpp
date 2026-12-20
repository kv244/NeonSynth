// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "state/AbSnapshots.h"
#include "plugin/NeonSynthProcessor.h"

namespace
{
    // The loudness reference (see AbSnapshots.h): a chord held at a fixed rate and block size.
    constexpr double referenceRate = 48000.0;
    constexpr int referenceBlock = 512;
    constexpr double referenceSeconds = 1.5;
    constexpr int referenceNotes[] = { 48, 55, 64 };   // C3 G3 E4
    constexpr juce::uint8 referenceVelocity = 100;
}

AbSnapshots::AbSnapshots (NeonSynthProcessor& processor, PresetManager& presets)
    : owner (processor), presetManager (presets)
{
}

AbSnapshots::~AbSnapshots()
{
    stopTimer();
}

bool AbSnapshots::choose (Slot slot)
{
    if (slot == heard)
        return true;

    if (slot == Slot::b && ! bSet)
    {
        // The first B: the heard sound, copied. Both slots hold it now, and B is heard.
        store (Slot::b);
        slots[(size_t) index (Slot::a)] = slots[(size_t) index (Slot::b)];
        heard = Slot::b;
        bSet = true;
        equal = true;
        lastLiveSound = slots[(size_t) index (Slot::b)].sound;
        liveNeedsMeasuring = false;
        startTimerHz (refreshHz);
        updateTrim();
        changed();
        return true;
    }

    // The heard slot keeps its edits; the other is put back. The heard slot's record (its
    // sound and loudness, if measured) is the stored snapshot's, which is live from now on.
    auto outgoing = presetManager.takeSnapshot();
    if (! presetManager.restoreSnapshot (slots[(size_t) index (slot)].snapshot))
        return false;

    auto& left = slots[(size_t) index (heard)];
    left.sound = soundOf (outgoing.state);
    const bool unchanged = left.measured && ! liveNeedsMeasuring;   // measured as it is now
    left.snapshot = std::move (outgoing);
    left.measured = unchanged;

    heard = slot;
    lastLiveSound = liveSound();
    liveNeedsMeasuring = false;
    equal = lastLiveSound == slots[(size_t) index (otherOf (heard))].sound;
    updateTrim();
    changed();
    return true;
}

bool AbSnapshots::copy (Slot from, Slot to)
{
    if (from == to || (from == Slot::b && ! bSet))
        return false;

    if (to == heard)
    {
        // The other slot onto the heard one: load it.
        if (! presetManager.restoreSnapshot (slots[(size_t) index (from)].snapshot))
            return false;
        slots[(size_t) index (to)] = slots[(size_t) index (from)];
        lastLiveSound = liveSound();
        liveNeedsMeasuring = false;
    }
    else
    {
        store (to);   // the heard sound into the other slot ([A>B])
        if (! bSet)
        {
            bSet = true;
            startTimerHz (refreshHz);
        }
    }
    equal = true;
    updateTrim();
    changed();
    return true;
}

void AbSnapshots::clearB()
{
    if (! bSet)
        return;
    if (heard == Slot::b)
    {
        presetManager.restoreSnapshot (slots[(size_t) index (Slot::a)].snapshot);
        heard = Slot::a;
    }
    stopTimer();
    slots[(size_t) index (Slot::b)] = {};
    slots[(size_t) index (Slot::a)].snapshot = {};   // A is live; its stored copy is not needed
    bSet = false;
    equal = false;
    liveNeedsMeasuring = false;
    setTrim (0.0f);
    changed();
}

juce::String AbSnapshots::describeTrim() const
{
    if (! bSet || trimDb > -shownTrimDb)
        return {};
    const auto name = heard == Slot::a ? juce::String ("A") : juce::String ("B");
    const auto other = heard == Slot::a ? juce::String ("B") : juce::String ("A");
    return name + ": played " + juce::String (-trimDb, 1) + " dB quieter, to match " + other + "'s loudness";
}

void AbSnapshots::refresh (bool measureNow)
{
    if (! bSet)
        return;

    const auto live = liveSound();
    const auto now = juce::Time::getMillisecondCounter();
    if (live != lastLiveSound)
    {
        lastLiveSound = live;
        lastLiveChangeMs = now;
        liveNeedsMeasuring = true;
    }

    bool update = false;
    if (const bool same = live == slots[(size_t) index (otherOf (heard))].sound; same != equal)
    {
        equal = same;
        update = true;
    }
    if (liveNeedsMeasuring && (measureNow || now - lastLiveChangeMs >= (juce::uint32) settleMs))
    {
        liveNeedsMeasuring = false;
        slots[(size_t) index (heard)].measured = false;   // measured again by updateTrim(), unless equal
        update = true;
    }
    if (update)
    {
        updateTrim();
        changed();   // the copy button follows equality, the tooltip the trim
    }
}

float AbSnapshots::measureDb (const juce::MemoryBlock& state)
{
    // A private processor, made for the measurement and gone after it: nothing of the reference
    // (voices still sounding, the effects' tails) can leak into the next one, and it never
    // touches the processor that is playing. Message thread; about the cost of rendering 1.5 s.
    ++numMeasurements;
    auto renderer = std::make_unique<NeonSynthProcessor>();
    renderer->getMidiLearn().setDefaultFile ({});   // never the user's saved mapping
    renderer->setRateAndBufferSizeDetails (referenceRate, referenceBlock);
    renderer->setStateInformation (state.getData(), (int) state.getSize());
    renderer->prepareToPlay (referenceRate, referenceBlock);
    renderer->reset();

    juce::AudioBuffer<float> buffer (2, referenceBlock);
    juce::MidiBuffer midi;
    const int total = juce::roundToInt (referenceRate * referenceSeconds);
    double sumOfSquares = 0.0;
    juce::int64 values = 0;
    for (int done = 0; done < total; done += referenceBlock)
    {
        const int length = juce::jmin (referenceBlock, total - done);
        buffer.setSize (2, length, false, false, true);
        midi.clear();
        if (done == 0)
            for (const int note : referenceNotes)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, referenceVelocity), 0);
        renderer->processBlock (buffer, midi);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const auto* samples = buffer.getReadPointer (ch);
            for (int i = 0; i < length; ++i)
                sumOfSquares += (double) samples[i] * (double) samples[i];
            values += length;
        }
    }
    renderer->releaseResources();

    const double meanSquare = values > 0 ? sumOfSquares / (double) values : 0.0;
    return meanSquare > 0.0 ? (float) (10.0 * std::log10 (juce::jmax (meanSquare, 1.0e-30))) : -200.0f;
}

juce::String AbSnapshots::soundOf (const juce::MemoryBlock& state)
{
    auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    if (xml == nullptr)
        return {};
    for (int i = xml->getNumAttributes(); --i >= 0;)
        if (PresetManager::isViewProperty (xml->getAttributeName (i)))
            xml->removeAttribute (xml->getAttributeName (i));
    if (auto* sample = xml->getChildByName (StateFormat::sampleId))
        sample->removeAttribute (StateFormat::sampleFlacId);
    return xml->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}

juce::String AbSnapshots::liveSound()
{
    juce::MemoryBlock state;
    owner.getSoundForComparison (state);
    return soundOf (state);
}

void AbSnapshots::store (Slot slot)
{
    const auto& live = slots[(size_t) index (heard)];
    const bool measured = live.measured && ! liveNeedsMeasuring;
    const float loudness = live.loudnessDb;

    auto& s = slots[(size_t) index (slot)];
    s.snapshot = presetManager.takeSnapshot();
    s.sound = soundOf (s.snapshot.state);
    s.measured = measured;
    s.loudnessDb = loudness;
}

float AbSnapshots::loudnessOf (Slot slot)
{
    auto& s = slots[(size_t) index (slot)];
    if (! s.measured)
    {
        s.loudnessDb = measureDb (slot == heard ? presetManager.takeSnapshot().state : s.snapshot.state);
        s.measured = true;
    }
    return s.loudnessDb;
}

void AbSnapshots::updateTrim()
{
    if (! bSet || equal)
    {
        if (bSet)
        {
            // The same sound: the same loudness, without a render.
            auto& live = slots[(size_t) index (heard)];
            auto& other = slots[(size_t) index (otherOf (heard))];
            if (other.measured != live.measured)
            {
                auto& unknown = live.measured ? other : live;
                unknown.loudnessDb = live.measured ? live.loudnessDb : other.loudnessDb;
                unknown.measured = true;
            }
        }
        setTrim (0.0f);
        return;
    }

    const float heardDb = loudnessOf (heard);
    const float otherDb = loudnessOf (otherOf (heard));
    if (heardDb < silenceDb || otherDb < silenceDb)
        setTrim (0.0f);
    else
        setTrim (juce::jlimit (-maxTrimDb, 0.0f, otherDb - heardDb));
}

void AbSnapshots::setTrim (float db)
{
    trimDb = db;
    trimGain.store (juce::Decibels::decibelsToGain (db), std::memory_order_relaxed);
}

void AbSnapshots::changed()
{
    sendChangeMessage();
}
