// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/Visualizer.h"
#include "gui/LandscapeScene.h"

Visualizer::Visualizer (NeonSynthProcessor& p, juce::LookAndFeel& tooltipLook)
    : processor (p), look (tooltipLook)
{
}

Visualizer::~Visualizer()
{
    close();
}

void Visualizer::open()
{
    closeWanted = false;
    if (window == nullptr)
    {
        feed = std::make_unique<VisualizerFeed>();
        window = std::make_unique<VisualizerWindow> (std::make_unique<LandscapeScene>(), firstEngine, look, settingsFolder);
        window->onClose = [this] { closeWanted = true; };
        processor.setHeardCycleWanted (NeonSynthProcessor::HeardWish::visualizer, true);
    }
    window->bringToFront();
}

void Visualizer::close()
{
    if (window == nullptr)
        return;
    processor.setHeardCycleWanted (NeonSynthProcessor::HeardWish::visualizer, false);
    window.reset();
    feed.reset();
}

void Visualizer::tick (const HeardCycle::Frame* heard, bool fromHeard, const SignalHistory& history, double sampleRate, float lowestHz)
{
    if (std::exchange (closeWanted, false))
        close();
    if (window == nullptr)
        return;

    std::array<float, NeonSynthProcessor::numVoices> ages {};
    const auto& voices = processor.getVoiceViews();
    for (size_t i = 0; i < ages.size(); ++i)
        ages[i] = voices[i].active.load (std::memory_order_relaxed) ? voices[i].secondsSinceOn.load (std::memory_order_relaxed) : -1.0f;
    const int starts = feed->countNoteStarts (ages);

    window->tick (fromHeard ? feed->fromHeard (heard, starts) : feed->fromOutput (history, sampleRate, lowestHz, starts));
}
