// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/HelpOverlay.h"

HelpOverlay::HelpOverlay (int designWidth, int designHeight)
    : baseWidth (designWidth), baseHeight (designHeight)
{
    buildColumns();
    setWantsKeyboardFocus (true);
}

void HelpOverlay::paint (juce::Graphics& g)
{
    // Static text over the editor: drawn once into an image and blitted after that,
    // because the overlay repaints whenever a meter or the scope underneath it does.
    page.paint (g, getLocalBounds(), [this] (juce::Graphics& pg) { paintPage (pg); });
}

bool HelpOverlay::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }
    return false;
}

void HelpOverlay::show()
{
    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
    escapeWasDown = isEscapeHeldInFront();   // a key already down when it opened doesn't count
    startTimerHz (escapePollHz);
}

void HelpOverlay::visibilityChanged()
{
    if (! isVisible())
        stopTimer();
}

void HelpOverlay::pollEscapeKey()
{
    const bool down = isEscapeHeldInFront();
    const bool pressed = down && ! escapeWasDown;
    escapeWasDown = down;
    if (pressed)
        dismiss();
}

bool HelpOverlay::dismiss()
{
    if (! isVisible())
        return false;
    close();
    return true;
}

juce::String HelpOverlay::versionText()
{
    return "v" + juce::String (NEONSYNTH_VERSION_STRING);   // CMakeLists.txt's project VERSION
}

void HelpOverlay::paintPage (juce::Graphics& g) const
{
    g.fillAll (neon::crt::screenEdge.withAlpha (0.95f));

    // Frame: a 1 px phosphor line, square corners, a faint halo outside and inside.
    const juce::Rectangle<float> frame { 20.0f, 16.0f, (float) baseWidth - 40.0f, (float) baseHeight - 32.0f };
    const auto hue = neon::crt::phosphorGlow;
    g.setColour (hue.withAlpha (0.05f));
    g.drawRect (frame.expanded (3.0f), 3.0f);
    g.setColour (hue.withAlpha (0.10f));
    g.drawRect (frame.expanded (1.0f), 2.0f);
    g.setColour (hue.withAlpha (0.06f));
    g.drawRect (frame.reduced (1.0f), 3.0f);
    g.setColour (hue.withAlpha (0.65f));
    g.drawRect (frame, 1.0f);

    // The version in the title, so a screenshot or a question says which NeonSynth it is.
    neon::crt::drawGlowText (g, "> NEON SYNTH " + versionText() + " - QUICK HELP", { 40.0f, 24.0f, 700.0f, 36.0f },
                             neon::crt::phosphor, neon::crt::displayFont (32.0f), juce::Justification::left);

    g.setColour (neon::crt::phosphorDim);
    g.setFont (neon::crt::labelFont (13.0f));
    g.drawText ("Click anywhere or press Esc to close", baseWidth - 680, 24, 640, 18,
                juce::Justification::right);
    // This page is the short version; the manual has every control in full.
    g.drawText ("More in the User Manual: Start menu > NeonSynth, or github.com/kv244/NeonSynth", baseWidth - 680, 42, 640, 18,
                juce::Justification::right);

    // A dotted rule under the header, like a terminal's separator line.
    g.setColour (neon::crt::phosphorDim.withAlpha (0.45f));
    for (float x = 40.0f; x < (float) baseWidth - 40.0f; x += 6.0f)
        g.fillRect (x, 64.0f, 3.0f, 1.0f);

    for (size_t i = 0; i < columns.size(); ++i)
    {
        const juce::Rectangle<float> area { columnX[i], columnTop, columnWidth, (float) baseHeight - 100.0f };

        // The headings' halo: the same layout with only the headings drawn, faint,
        // a pixel off in each direction, under the text itself.
        juce::TextLayout halo;
        halo.createLayout (glows[i], columnWidth);
        for (const auto& [dx, dy] : { std::pair { -1.0f, 0.0f }, std::pair { 1.0f, 0.0f }, std::pair { 0.0f, -1.0f }, std::pair { 0.0f, 1.0f } })
            halo.draw (g, area.translated (dx, dy));

        juce::TextLayout layout;
        layout.createLayout (columns[i], columnWidth);
        layout.draw (g, area);
    }
}

float HelpOverlay::getColumnBottom (size_t column) const
{
    juce::TextLayout layout;
    layout.createLayout (columns[column], columnWidth);
    return columnTop + layout.getHeight();
}

void HelpOverlay::close()
{
    setVisible (false);
    if (onClose != nullptr)
        onClose();
}

void HelpOverlay::addSection (size_t column, const Section& section, juce::Colour colour)
{
    const auto heading = "> " + juce::String (section.first) + "\n";
    const auto headingFont = neon::crt::displayFont (22.0f);
    const auto bodyFont    = neon::crt::labelFont (13.0f);
    const auto gapFont     = neon::crt::labelFont (6.0f);

    // Headings in the panel hue, lifted towards white so they read as lit phosphor.
    columns[column].append (heading, headingFont, colour.interpolatedWith (juce::Colours::white, 0.35f));
    glows[column].append (heading, headingFont, colour.withAlpha (0.28f));

    for (const auto* line : section.second)
    {
        columns[column].append (juce::String (line) + "\n", bodyFont, neon::crt::phosphor.withAlpha (0.92f));
        glows[column].append (juce::String (line) + "\n", bodyFont, juce::Colours::transparentBlack);
    }

    columns[column].append ("\n", gapFont, colour);   // gap before the next heading
    glows[column].append ("\n", gapFont, juce::Colours::transparentBlack);
}

void HelpOverlay::buildColumns()
{
    for (auto* set : { &columns, &glows })
        for (auto& c : *set)
        {
            c.setWordWrap (juce::AttributedString::byWord);
            c.setLineSpacing (1.5f);
        }

    // Left column: the step sequencer.
    addSection (0, { "STEP SEQUENCER", {
        "RUN starts and stops the pattern.",
        "SYNC follows the DAW's tempo and play. Standalone or SYNC off: TEMPO sets the speed.",
        "Rate is the step length: 1/16 = four steps per beat, T = triplets.",
        "SWING delays every second step. GATE sets how long each note lasts." } }, neon::amber);

    addSection (0, { "EDITING STEPS", {
        "Click: switch a step on or off (its note is kept).",
        "Drag up / down: change the note (one semitone per 6 px, or one scale note with SCALE on). The wheel nudges it.",
        "Drag the velocity bar at the bottom (or shift-drag anywhere): velocity, the step's accent. Shift + wheel nudges it.",
        "TIE holds the note into the next step. SLD slides into the next step's note at GLIDE time." } }, neon::amber);

    addSection (0, { "PATTERN ROW", {
        "LENGTH: the pattern repeats after 1 to 16 steps. KEY + SCALE: choosing them fills the steps with the scale, rising from octave 3 (UNDO undoes it).",
        "ENTER: switch it on, click a step, play keys: each fills a step and moves on.",
        "TOOLS: shift, octave up / down, reverse, randomise, clear. UNDO (or Ctrl+Z) steps back." } }, neon::amber);

    addSection (0, { "MODES", {
        "Layer: the pattern plays along with your keyboard.",
        "Replace: the pattern only; keyboard notes are ignored.",
        "Transpose: the pattern plays while you hold a key, shifted by that key's distance from C4 (hold C5 for an octave up)." } }, neon::amber);

    addSection (0, { "SHAPE (Oscillator and Random)", {
        "The strip shows one cycle of the wave after CHOP and Fold. Click a step to chop it; drag to draw each step's depth (top = fully chopped); double-click resets.",
        "OVERTONE: how far the shaded steps are cut (100% silences them, 200% turns them upside down). COMB repeats the pattern within each cycle.",
        "NOISE fades the wave into white noise. FOLD folds it back on itself for brighter harmonics; DRIVE sets how hard." } }, neon::cyan);

    addSection (0, { "FOURIER (above the strip; v1.12)", {
        "CUSTOM plays a wave built from 32 harmonics, set as bars in the HARMONICS view; HARMONICS sets how many play. BUILD adds them one by one.",
        "NAIVE switches band-limiting off: harmonics above half the sample rate fold back down (red on the SPECTRUM). DRAW: draw one cycle in the strip." } }, neon::cyan);

    addSection (0, { "MOVEMENT (MODULATION panel)", {
        "LFO: a slow wave (Sine, Triangle, Square, Saw, or Random: a new level each cycle). RATE sets its speed in Hz; with SYNC it is a note length that follows the tempo.",
        "PITCH, CUTOFF and AMP set how far it moves the pitch (semitones), the filter (octaves; the green band under CUTOFF) and the level (tremolo). At 0 it does nothing.",
        "Pitch bend and mod wheel work from any MIDI keyboard or controller. BEND: the range in semitones each way. VIBRATO: the wheel's vibrato depth at the top, in cents.",
        "GLIDE: how long a note takes to slide from the last one. LEGATO (at MONO): a key played over a held one glides there without a new attack.",
        "HOLD (in the header) keeps your keys sounding after you let go, until you switch it off.",
        "VEL beside AMP, INDEX, DRIVE, AMOUNT, FEEDBACK: harder notes move each further." } }, neon::green);

    // Right column: the synth and getting sound out.
    addSection (1, { "SOUND", {
        "SOURCE: the oscillator (its Waveform), Random (16 drifting steps), the sample, or Granular.",
        "ENVELOPE: attack, decay, sustain and release of every note. AMP: loudness, FILTER: the cutoff, PITCH: a drop of AMOUNT over DECAY. Drag the points or turn the knobs; double-click a point to reset it.",
        "FILTER: CUTOFF and the mode (low-pass, high-pass, band-pass, notch); ON switches it in. RES boosts the cutoff; near 100% it rings on its own. DRIVE soft-clips before the filter. ENV: octaves the filter envelope moves the cutoff; VEL: how far harder notes open it.",
        "GAIN: the output fader beside the meter (double-click: 0 dB). WIDTH spreads notes left and right by pitch; 0% is mono.",
        "CHARACTER colours the whole synth, each frequency differently (six kinds, from Analog Warmth to Bitecrusher); MIX sets how much. MIX 0% switches it off.",
        "VOICES: each lit voice shows its note; click a light to set how many can play (1 = mono). SCOPE / SPECTRUM switch the display.",
        "SCANLINES (in the header): the CRT lines on or off." } }, neon::cyan);

    addSection (1, { "PAGES (v1.14, v1.15)", {
        "PLAY (Ctrl+1): envelope, filter, LFO. FEEDBACK (Ctrl+2): PITCH, FOLD, DELAY and its TUNE.",
        "FX (Ctrl+3), on all the voices: CHORUS RATE and DEPTH; ECHO TIME, or with SYNC a note length; FEEDBACK, TONE, PING-PONG. Each MIX 0 = off." } }, neon::violet);

    addSection (1, { "SAMPLE", {
        "LOAD a WAV, AIFF or FLAC file (or drop one on the synth). PAD goes back to the built-in pad.",
        "ROOT is the key that plays the file at its own pitch. Drag the cyan line to set the start and the amber brackets to set the loop.",
        "One-shot plays to the end; Loop loops while the note sounds; Loop until release loops while the key is held. XFADE smooths the loop point." } }, neon::cyan);

    addSection (1, { "GRANULAR", {
        "POS places the cloud in the sample (or drag on the waveform); SCAN moves it, 0 freezes it. SIZE and DENS set grain length and grains per second.",
        "SPRAY scatters the grains around POS; JITTER detunes each one. ROOT works as for Sample." } }, neon::magenta);

    addSection (1, { "RING AND FM (the RING tab; v1.13)", {
        "A hidden sine carrier: RATIO x the note with TRACK on, or HZ with it off. MIX multiplies any source by it (ring modulation: bells, clangs).",
        "INDEX swings the Oscillator's or Random's phase with it (FM). MIX 0 and INDEX 0 switch both off; the SPECTRUM marks the carrier." } }, neon::cyan);

    addSection (1, { "PLAYING NOTES", {
        "MIDI keyboard in the Standalone: tick it under MIDI inputs in Options > Audio/MIDI Settings. No keyboard? Keys Q-I and A-K play steps 1-16 while held, RUN plays the pattern, or use VMPK with loopMIDI.",
        "No sound? Check the output device and its channels there. Laptop speakers barely play below 200 Hz: play higher, or use headphones." } }, neon::cyan);

    addSection (1, { "PRESETS AND SAVING", {
        "The preset bar: < and > step through the presets; click the name for the menu; SAVE keeps your sound in Documents/NeonSynth/Presets.",
        "The pattern, the sample (up to 10 MB, else its path) and every setting are saved with the DAW project and by the Standalone." } }, neon::cyan);
}
