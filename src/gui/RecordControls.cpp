// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/RecordControls.h"
#include "gui/NeonStyle.h"

RecordControls::RecordControls (Recorder& r, PresetManager& p, update::Settings& s, std::function<double()> sessionSampleRate)
    : recorder (r), presets (p), settings (s), sampleRate (std::move (sessionSampleRate))
{
    strip.setComponentID ("recStrip");
    dialog.setComponentID ("takeDialog");
    strip.button.onClick = [this]
    {
        if (strip.getState() == RecordStrip::State::saved)
        {
            if (reveal && lastResult.wav.existsAsFile())
                reveal (lastResult.wav);
        }
        else
        {
            recorder.stop();
            refreshStrip();
        }
    };
    dialog.freeName = [] (const juce::File& folder, const juce::String& name) { return takes::freeName (folder, name); };
    dialog.onSave = [this] { saveTake(); };
    dialog.onDiscard = [this] { discardTake(); };
    dialog.onChangeFolder = [this] { chooseFolder(); };
}

RecordControls::~RecordControls()
{
    *alive = false;
}

juce::File RecordControls::getFolder() const
{
    const auto chosen = settings.recordingsFolder();
    return chosen != juce::File() ? chosen : takes::defaultFolder();
}

juce::PopupMenu::Item RecordControls::recordMenuItem (int itemId) const
{
    juce::PopupMenu::Item item;
    item.itemID = itemId;
    const auto stopColour = neon::red.interpolatedWith (juce::Colours::white, 0.35f);   // lit (red)
    if (take != nullptr || saving)
    {
        item.text = "Recording: save or discard";
        item.isEnabled = false;
        return item;
    }
    switch (recorder.getState())
    {
        case Recorder::State::armed:
            item.text = "Stop (nothing played yet)";
            item.colour = stopColour;
            break;
        case Recorder::State::recording:
        {
            const double left = (double) recorder.getMaxSamples() - (double) recorder.getNumSamples();
            item.text = "Stop recording (" + takes::formatMinutes (std::ceil (left / juce::jmax (1.0, recorder.getSampleRate()) - 1.0e-9)) + " left)";
            item.colour = stopColour;
            break;
        }
        case Recorder::State::tail:
            item.text = "Stop now (cut the tail)";
            item.colour = stopColour;
            break;
        case Recorder::State::take:
            item.text = "Recording: save or discard";
            item.isEnabled = false;
            break;
        case Recorder::State::idle:
            item.text = "Record what you play...";
            break;
    }
    return item;
}

juce::PopupMenu::Item RecordControls::folderMenuItem (int itemId) const
{
    juce::PopupMenu::Item item;
    item.itemID = itemId;
    item.text = "Show the recordings folder";
    item.isEnabled = getFolder().isDirectory();
    return item;
}

void RecordControls::recordOrStop()
{
    if (take != nullptr || saving)
        return;   // the dialog decides first
    if (recorder.getState() == Recorder::State::idle)
    {
        startKnown = false;
        lastResult = {};
        resultUntilMs = 0.0;
        recorder.arm (sampleRate != nullptr ? sampleRate() : 0.0);   // the take's buffer, allocated here
    }
    else
        recorder.stop();
    refreshStrip();
}

void RecordControls::showRecordingsFolder()
{
    if (const auto folder = getFolder(); folder.isDirectory() && reveal)
        reveal (folder);
}

void RecordControls::tick (const float* left, const float* right, int numFrames)
{
    float peaks[2] {};
    for (int i = 0; i < numFrames; ++i)
    {
        peaks[0] = juce::jmax (peaks[0], std::abs (left[i]));
        peaks[1] = juce::jmax (peaks[1], std::abs (right[i]));
    }
    strip.setLevels (peaks[0], peaks[1]);
    refreshStrip();
}

void RecordControls::refreshStrip()
{
    using S = RecordStrip::State;
    const double limit = Recorder::maxSeconds;
    if (take != nullptr)
    {
        strip.show (S::take, takeSeconds, limit);
        return;
    }
    if (saving)
    {
        strip.show (S::saving, takeSeconds, limit);
        return;
    }

    switch (recorder.getState())
    {
        case Recorder::State::armed:
            strip.show (S::armed, 0.0, limit);
            return;
        case Recorder::State::recording:
        case Recorder::State::tail:
            if (! startKnown)
            {
                startKnown = true;   // the first tick that sees it: the first sample was this long ago
                takeStart = now() - juce::RelativeTime::seconds (recorder.getSecondsRecorded());
            }
            strip.show (recorder.getState() == Recorder::State::tail ? S::tail : S::recording, recorder.getSecondsRecorded(), limit);
            return;
        case Recorder::State::take:
            openDialog();
            return;
        case Recorder::State::idle:
            break;
    }

    if (lastResult.wav != juce::File() && juce::Time::getMillisecondCounterHiRes() < resultUntilMs)
    {
        if (lastResult.ok)
            strip.show (S::saved, takeSeconds, limit);
        else
            strip.show (S::failed, takeSeconds, limit, lastResult.reason,
                        "Could not save to " + lastResult.wav.getFullPathName() + ": " + lastResult.reason);
        return;
    }
    strip.show (S::hidden, 0.0, limit);
}

void RecordControls::openDialog()
{
    // The sound as it was when the take ended (Julian's answer 4): taken now, before anything can change it.
    snapshot = presets.takeSnapshot();
    if (! startKnown)
        takeStart = now() - juce::RelativeTime::seconds (recorder.getSecondsRecorded());
    take = recorder.collect();
    if (take == nullptr)
        return;
    takeSeconds = take->seconds();
    strip.show (RecordStrip::State::take, takeSeconds, Recorder::maxSeconds);
    dialog.open (takes::defaultName (takeStart), getFolder(), takeSeconds, take->sampleRate);
}

void RecordControls::discardTake()
{
    take.reset();   // nothing is written, neither file
    snapshot = {};
    dialog.close();
    refreshStrip();
}

void RecordControls::saveTake()
{
    const auto name = dialog.getNameToSave();
    if (take == nullptr || name.isEmpty())
        return;

    const auto wav = dialog.getFolder().getChildFile (name + takes::wavExtension);
    std::shared_ptr<Recorder::Take> audio (take.release());
    auto preset = dialog.savesPreset() ? std::make_shared<PresetManager::Snapshot> (std::move (snapshot)) : nullptr;
    snapshot = {};
    saving = true;
    dialog.close();
    refreshStrip();

    // The file is written off the message thread (and never on the audio thread); the reply comes back to it.
    const std::weak_ptr<bool> weak = alive;
    juce::Thread::launch ([this, weak, audio, preset, wav]
    {
        auto result = takes::write (audio->audio, audio->numSamples, audio->sampleRate, wav, preset.get());
        juce::MessageManager::callAsync ([this, weak, result]
        {
            if (const auto stillHere = weak.lock(); stillHere != nullptr && *stillHere)
                showResult (result);
        });
    });
}

void RecordControls::showResult (const takes::Result& result)
{
    saving = false;
    lastResult = result;
    resultUntilMs = juce::Time::getMillisecondCounterHiRes() + 1000.0 * resultSeconds;
    refreshStrip();
}

void RecordControls::chooseFolder()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose the folder for recordings", dialog.getFolder(), "", true);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this, weak = std::weak_ptr<bool> (alive)] (const juce::FileChooser& fc)
                          {
                              if (weak.lock() == nullptr)
                                  return;
                              if (const auto folder = fc.getResult(); folder != juce::File())
                              {
                                  settings.setRecordingsFolder (folder);   // remembered beside "check-at-start"
                                  dialog.setFolder (folder);
                              }
                          });
}
