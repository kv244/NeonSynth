// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The arpeggiator in the window (v1.18.3): the ARP and ARP OCT menus and their places, what is
    dimmed and why (the hints), the header's line in each of its states and when it is too wide,
    the step grid's cells (played, to come, rest, STORED while edited), and ENTER's pause.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target ArpGuiTests
    Run the resulting ArpGuiTests executable; it exits non-zero on failure.
    --write <folder> only saves the window with ARP playing, a chord arpeggiated, ARP with no key
    held, a step's STORED note and the two menus as PNGs at 200%, for review.
    On Linux it needs an X display (in CI: xvfb-run).
*/
#include "EditorTestHelpers.h"
#include "gui/MidiLearnOverlay.h"

using namespace editortest;

namespace
{
    using NoteSlot = StepGrid::NoteSlot;
    constexpr float dimmed = 0.45f;
    constexpr int sixteenth = 6000;   // samples in a step at 48 kHz, 120 BPM (the defaults)

    const juce::String keysHint  = "ARP: hold keys for the pitches. The pattern gives the rhythm";
    const juce::String chordHint = "ARP: hold a key for its chord. The pattern gives the rhythm";

    /** Renders `numSamples` in blocks, with these keys going down (or up) at the start. */
    void render (NeonSynthProcessor& p, int numSamples, std::initializer_list<int> keys = {}, bool down = true)
    {
        juce::MidiBuffer midi;
        for (int key : keys)
            midi.addEvent (down ? juce::MidiMessage::noteOn (1, key, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, key), 0);
        while (numSamples > 0)
        {
            const int block = juce::jmin (512, numSamples);
            juce::AudioBuffer<float> buffer (2, block);
            buffer.clear();
            p.processBlock (buffer, midi);
            midi.clear();
            numSamples -= block;
        }
    }

    HarmonyText::ArpInputs poolOf (std::initializer_list<int> notes, int playingSlot, int octaveUp = 0, int octaves = 1)
    {
        HarmonyText::ArpInputs in;
        for (int note : notes)
            in.arp.pool[(size_t) in.arp.count++] = note;
        in.arp.playingSlot = playingSlot;
        in.arp.playingNote = playingSlot >= 0 ? in.arp.pool[(size_t) playingSlot] + 12 * octaveUp : -1;
        in.octaves = octaves;
        return in;
    }

    /** The text of the pill, "" if there is none, "several" if more than one. */
    juce::String pillOf (const HarmonyText::Line& line)
    {
        juce::String found;
        for (const auto& segment : line)
            if (segment.pill)
                found = found.isEmpty() ? segment.text.trim() : juce::String ("several");
        return found;
    }

    void checkText (const juce::String& shown, const juce::String& expected, const juce::String& what)
    {
        check (shown == expected, what + ": \"" + expected + "\"" + (shown == expected ? juce::String() : " (shows \"" + shown + "\")"));
    }

    //==========================================================================
    /** The line's words and colours alone (HarmonyText::buildArp). */
    void lineTests()
    {
        constexpr float width = 420.0f;   // the readout's
        const auto textOf = [&] (const HarmonyText::ArpInputs& in) { return HarmonyText::plainText (HarmonyText::buildArp (in, width)); };

        std::printf ("ARP's header line\n");
        check (HarmonyText::buildArp ({}, width).empty(), "no pool: no line");
        auto in = poolOf ({ 48, 52, 55 }, 1);
        auto line = HarmonyText::buildArp (in, width);
        checkText (HarmonyText::plainText (line), "C: C3 E3 G3", "C E G held");
        check (pillOf (line) == "E3" && line[2].colour == juce::Colour (0xff8dffd0) && line[2].bold, "the note sounding, E3, is the lit pill");
        checkText (textOf (poolOf ({ 55, 52, 48 }, 0)), "C: G3 E3 C3", "Down lists the pool high to low, the chord still named from its bass");
        checkText (textOf (poolOf ({ 48, 49, 50 }, 0)), "ARP: C3 C#3 D3", "no chord name: ARP:");

        in = poolOf ({ 55, 48, 63, 58, 53, 62, 60, 67, 57 }, 2, 1, 2);
        line = HarmonyText::buildArp (in, width);
        checkText (HarmonyText::plainText (line), "ARP: G3 C3 D#5 A#3 F3 D4 C4 G4 A3  x2 oct", "As played, 2 octaves: the order pressed, the pill in the octave it sounds in");
        check (pillOf (line) == "D#5" && line.back().colour == neon::crt::phosphorDim, "D#4 played an octave up reads D#5");

        in = poolOf ({ 48, 52, 55 }, 0);
        in.scale = StepSequencer::Scale::major;
        checkText (textOf (in), "C: C3 E3 G3   I in C Major", "with SCALE on, its place in the scale");
        in = poolOf ({ 48, 54 }, 1);
        in.scale = StepSequencer::Scale::major;
        line = HarmonyText::buildArp (in, width);
        checkText (HarmonyText::plainText (line), "ARP: C3 F#3   F# not in C Major", "a note outside SCALE");
        check (line[2].pill && line[2].colour == neon::amber, "its pill is amber");
        in.arp.playingSlot = in.arp.playingNote = -1;
        check (HarmonyText::buildArp (in, width)[2].colour == neon::amber && pillOf (HarmonyText::buildArp (in, width)).isEmpty(), "and unlit, its name");

        in = poolOf ({ 57, 60, 64, 67 }, 1);
        in.chord.type = Chord::Type::minor7;
        in.chord.notes = Chord::build (Chord::Type::minor7, 57, 0, StepSequencer::Scale::off);
        in.chord.played = in.chord.notes.count;
        checkText (textOf (in), "Am7: A3 C4 E4 G4", "CHORD on: the chord's name");
        in = poolOf ({ 50, 53, 57 }, 0);
        in.chord.type = Chord::Type::diatonic;
        in.chord.notes = Chord::build (Chord::Type::diatonic, 50, 0, StepSequencer::Scale::off);
        checkText (textOf (in), "Dm: D3 F3 A3   Diatonic, SCALE off, using C Major", "Diatonic with SCALE off says its scale, as without ARP");

        // Too wide.
        in = poolOf ({ 45, 47, 48, 50, 52, 53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71 }, 0, 0, 2);
        in.key = 9;
        in.scale = StepSequencer::Scale::naturalMinor;
        checkText (textOf (in), "ARP: A2 B2 C3 D3 E3 F3 G3 A3 B3 C4 D4 E4 F4 G4 A4 B4  x2 oct", "too wide with its place in the scale: that goes first");
        checkText (textOf (poolOf ({ 55, 48, 63, 58, 53, 62, 60, 67, 57, 49, 52, 66, 59, 50, 56, 64 }, 0, 0, 4)),
                   "ARP: G3 C3 D#4 A#3 F3 D4 C4 G4 A3 C#3 E3 F#4 B3 D3 G#3 E4  x4 oct", "16 notes that fit all show");

        // The widest pool: sixteen sharps.
        in = poolOf ({ 37, 39, 42, 44, 46, 49, 51, 54, 56, 58, 61, 63, 66, 68, 70, 73 }, 0, 0, 4);
        juce::StringArray pages;
        bool fits = true, litOnce = true;
        for (int octave = 0; octave < 4; ++octave)
            for (int slot = 0; slot < 16; ++slot)
            {
                in.arp.playingSlot = slot;
                in.arp.playingNote = in.arp.pool[(size_t) slot] + 12 * octave;
                line = HarmonyText::buildArp (in, width);
                const auto text = HarmonyText::plainText (line);
                fits = fits && HarmonyText::widthOf (line) <= width;
                litOnce = litOnce && pillOf (line) == VoiceLeds::noteName (in.arp.playingNote);
                if (octave == 0)
                    pages.addIfNotAlreadyThere (text);
            }
        std::printf ("        (%s)\n        (%s)\n", pages[0].toRawUTF8(), pages[pages.size() - 1].toRawUTF8());
        check (fits, "16 sharps over 4 octaves: the line fits the 420 units unsqueezed, whichever note sounds");
        check (litOnce, "and always shows the one sounding, in its octave");
        check (pages.size() == 2 && pages[0].startsWith ("ARP: C#2 D#2 F#2") && pages[0].endsWith (" +3  x4 oct"), "the first page: +N after it for the hidden notes, then the octaves");
        check (pages[pages.size() - 1].startsWith ("ARP: +13 ") && pages[pages.size() - 1].endsWith (" C#5  x4 oct"), "the last page: +N before it");
    }

    //==========================================================================
    struct Window
    {
        EditorFixture& fixture;
        NeonSynthProcessor& processor = fixture.processor;
        juce::Component& ed = *fixture.editor;
        ChordReadout* readout = findType<ChordReadout> (ed);
        StepGrid* grid = findType<StepGrid> (ed);
        juce::ComboBox* arp = dynamic_cast<juce::ComboBox*> (find (ed, "arp"));
        juce::ComboBox* octaves = dynamic_cast<juce::ComboBox*> (find (ed, "arpOct"));
        juce::ComboBox* mode = dynamic_cast<juce::ComboBox*> (find (ed, "seqMode"));
        juce::Button* steps = dynamic_cast<juce::Button*> (find (ed, "chordSteps"));
        juce::Button* enter = dynamic_cast<juce::Button*> (find (ed, "seqEnter"));

        bool isWhole() const   { return readout && grid && arp && octaves && mode && steps && enter; }

        /** The line, once the editor's timer has shown it (or after a second, whatever it shows). */
        juce::String line (const juce::String& expected)
        {
            for (int tries = 0; tries < 50 && readout->getText() != expected; ++tries)
                pump (20);
            return readout->getText();
        }

        void letGoAndFade (std::initializer_list<int> keys)
        {
            render (processor, 512, keys, false);
            render (processor, 96000);
            pump (600);
        }
    };

    void menuTests (Window& w)
    {
        auto& processor = w.processor;
        std::printf ("\nThe two menus\n");
        check (boundsIn (w.ed, *w.arp) == juce::Rectangle<int> (860, 690, 96, 24)
                   && boundsIn (w.ed, *w.octaves) == juce::Rectangle<int> (960, 690, 68, 24), "ARP and ARP OCT sit between FIND and CHORD, where the layout puts them");
        juce::StringArray items;
        for (int i = 0; i < w.arp->getNumItems(); ++i)
            items.add (w.arp->getItemText (i));
        checkText (items.joinIntoString (", "), "Off, Up, Down, Up-Down, Down-Up, As played, Random", "ARP's entries");
        items.clear();
        for (int i = 0; i < w.octaves->getNumItems(); ++i)
            items.add (w.octaves->getItemText (i));
        checkText (items.joinIntoString (", "), "1 oct, 2 oct, 3 oct, 4 oct", "ARP OCT's");
        check (w.arp->getTitle() == "Arp" && w.octaves->getTitle() == "Arp Octaves", "screen readers read Arp and Arp Octaves");

        for (auto* box : { w.arp, w.octaves })
        {
            const auto* label = findType<juce::Label> (*box);
            if (label == nullptr) { check (false, "the menu's text"); continue; }
            const auto room = (float) label->getBorderSize().subtractedFrom (label->getLocalBounds()).getWidth();
            float widest = 0.0f;
            for (int i = 0; i < box->getNumItems(); ++i)
                widest = juce::jmax (widest, juce::GlyphArrangement::getStringWidth (label->getFont(), box->getItemText (i)));
            check (widest > 0.0f && widest <= room, box->getComponentID() + ": no entry is squeezed or cut (" + juce::String (widest, 1) + " of " + juce::String (room, 1) + ")");
        }

        w.octaves->setSelectedItemIndex (2, juce::sendNotificationSync);
        check (juce::roundToInt (valueOf (processor, "arpOct")) == 3, "choosing 3 oct sets ARP OCT to 3");
        set (processor, "arpOct", 4.0f);
        check (w.octaves->getText() == "4 oct", "and the menu follows the parameter");
        set (processor, "arpOct", 1.0f);

        if (auto* overlay = findType<MidiLearnOverlay> (w.ed))
        {
            auto& learn = processor.getMidiLearn();
            overlay->perform (MidiLearnOverlay::learnItem, indexOf (processor, "arp"));
            const juce::String armed = "LEARN ARP: move a knob or fader on your controller (Esc cancels)";
            set (processor, "arp", 1.0f);
            checkText (w.line (armed), armed, "MIDI learn arms ARP, and its status goes before ARP's line");
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 20, 0), 0);
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 20, 127), 1);
            processor.processBlock (buffer, midi);
            pump (100);
            check (learn.getController (indexOf (processor, "arp")) == 20, "a controller moved is learnt for it");
            learn.forgetAll();
            set (processor, "arp", 0.0f);
        }
        else check (false, "the MIDI learn overlay found");
    }

    void dimmingTests (Window& w)
    {
        auto& processor = w.processor;
        std::printf ("\nWhat ARP leaves without effect is dimmed, and says so\n");
        const auto modeHint = w.mode->getTooltip(), stepsHint = w.steps->getTooltip();
        const auto alphas = [&w] (float octaves, float mode, float steps)
        {
            pump (100);
            const auto is = [] (const juce::Component& c, float alpha) { return std::abs (c.getAlpha() - alpha) < 0.01f; };
            return is (*w.octaves, octaves) && is (*w.mode, mode) && is (*w.steps, steps)
                && w.octaves->isEnabled() && w.mode->isEnabled() && w.steps->isEnabled();
        };
        check (alphas (dimmed, 1.0f, 1.0f), "ARP Off: only ARP OCT is dim, and it can still be set");
        check (modeHint.startsWith ("Layer:") && stepsHint.startsWith ("CHORD STEPS: lit"), "MODE and STEPS have their own hints");
        checkText (w.arp->getTooltip(), "ARP: the keys you hold give the pitches, one at a time, and the pattern gives the rhythm. "
                   "It runs while a key is held (or latched by HOLD), without RUN. With CHORD on, the newest key's chord gives the pitches", "ARP's hint");
        checkText (w.octaves->getTooltip(), "ARP OCT: repeats the held notes over 1 to 4 octaves, going up. It takes effect while ARP is on", "ARP OCT's hint");

        set (processor, "arp", 1.0f);
        check (alphas (1.0f, dimmed, dimmed), "ARP Up: MODE and STEPS are dim, and can still be set; ARP OCT is not");
        checkText (w.mode->getTooltip(), "MODE has no effect while ARP is on: in every mode the keys go to the ARP", "MODE's hint");
        checkText (w.steps->getTooltip(), "CHORD STEPS has no effect while ARP is on: the ARP takes its pitches from the keys. "
                   "The step keys play single notes", "STEPS's hint");
        set (processor, "arp", 6.0f);
        check (alphas (1.0f, dimmed, dimmed), "Random: the same");

        set (processor, "arp", 0.0f);
        check (alphas (dimmed, 1.0f, 1.0f) && w.mode->getTooltip() == modeHint && w.steps->getTooltip() == stepsHint, "ARP Off again: all as before, hints too");
    }

    void headerTests (Window& w)
    {
        auto& processor = w.processor;
        std::printf ("\nThe header line in the window\n");
        checkText (w.line ({}), {}, "ARP Off, nothing held");
        set (processor, "arp", 1.0f);
        checkText (w.line (keysHint), keysHint, "ARP on, no key held");
        set (processor, "chord", 10.0f);   // Minor 7
        checkText (w.line (chordHint), chordHint, "with CHORD on");
        set (processor, "seqOn", 1.0f);
        set (processor, "seqSync", 0.0f);
        checkText (w.line (chordHint), chordHint, "RUN on, STEPS off: still ARP's hint, not \"Light STEPS\"");
        set (processor, "seqOn", 0.0f);
        set (processor, "seqSync", 1.0f);

        render (processor, sixteenth / 2, { 57 });
        checkText (w.line ("Am7: A3 C4 E4 G4"), "Am7: A3 C4 E4 G4", "CHORD Minor 7, A3 held: the chord's notes");
        w.letGoAndFade ({ 57 });

        set (processor, "chord", 2.0f);    // Major triad
        set (processor, "seqScale", 1.0f);
        render (processor, 512, { 50 });
        checkText (w.line ("D: D3 F#3 A3   Major triad not in C Major: silent"), "D: D3 F#3 A3   Major triad not in C Major: silent", "a chord SCALE silences: today's line");
        w.letGoAndFade ({ 50 });
        checkText (w.line (chordHint), chordHint, "let go, the hint");
        set (processor, "chord", 0.0f);
        set (processor, "seqScale", 0.0f);

        set (processor, "arpOct", 2.0f);
        render (processor, sixteenth / 2, { 48, 52, 55 });
        checkText (w.line ("C: C3 E3 G3  x2 oct"), "C: C3 E3 G3  x2 oct", "C E G held over 2 octaves");
        render (processor, 6 * sixteenth);   // steps 3, 4, 5, 7: E3 G3 C4 E4
        checkText (w.line ("C: C3 E4 G3  x2 oct"), "C: C3 E4 G3  x2 oct", "the slot sounding reads its octave");
        render (processor, 512, { 48, 52, 55 }, false);
        checkText (w.line ("C: C3 E3 G3  x2 oct"), "C: C3 E3 G3  x2 oct", "let go: the notes stay, none lit, while the lights glow");
        auto* handler = w.readout->getAccessibilityHandler();
        check (handler == nullptr || handler->getTitle() == w.readout->getText(), "screen readers read the line's text");
        render (processor, 96000);
        checkText (w.line (keysHint), keysHint, "then the hint comes back");
        set (processor, "arpOct", 1.0f);

        render (processor, sixteenth / 2, { 48, 52, 55 });
        checkText (w.line ("C: C3 E3 G3"), "C: C3 E3 G3", "held again");
        w.letGoAndFade ({ 48, 52, 55 });
        set (processor, "arp", 0.0f);
        checkText (w.line ({}), {}, "ARP Off: the line is empty again");
    }

    void gridTests (Window& w)
    {
        auto& processor = w.processor;
        auto& grid = *w.grid;
        std::printf ("\nThe step grid while ARP plays\n");
        // Steps 1 C3, 2 off, 3 D3, 4 E3 tied into 5 (off), 6 at 0% chance, 7 on ...: stored notes a scale apart.
        StepSequencer::Pattern pattern;
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            pattern[(size_t) i] = { i != 1 && i != 4, 36 + i, 100 };
        pattern[3].tie = true;
        pattern[5].chance = 0;
        processor.setSequencerPattern (pattern);
        pump (100);

        const auto ownHint = grid.hintForStep (0);
        const auto pictureOff = grid.createComponentSnapshot (grid.getLocalBounds());
        const auto slots = [&grid]
        {
            juce::String text;
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                text << "oenwr"[(int) grid.noteSlotOf (i)];   // own, edited, note, waiting, rest
            return text;
        };
        checkText (slots(), "oooooooooooooooo", "ARP Off: every step shows its own note");

        set (processor, "arp", 1.0f);
        pump (100);
        checkText (slots(), "wrwwrwwwwwwwwwww", "ARP on, nothing played: a box on each step that is on, a dash on the others");

        // Step 7 comes at 6 sixteenths.
        render (processor, 6 * sixteenth + 1000, { 60, 64, 67 });
        pump (100);
        checkText (slots(), "nrnnnwnwwwwwwwww", "after step 7: the ARP notes, a tie's too; a step its chance skipped keeps its box");
        check (grid.noteShownOn (0) == 60 && grid.noteShownOn (2) == 64 && grid.noteShownOn (3) == 67 && grid.noteShownOn (4) == 67 && grid.noteShownOn (6) == 60,
               "C4 E4 G4, G4 held into step 5, C4 again");
        checkText (grid.hintForStep (7), "ARP is on: your keys give the pitches, these steps the rhythm; a step shows its ARP note once it has played.  "
                   "Click: step on/off.  Drag the velocity bar (or shift-drag): velocity.  TIE / SLD: hold into the next step / glide to it.  "
                   "Alt-drag (or Ctrl-drag): the chance the step plays.  Drag up/down or wheel: the step's own note (now G2), "
                   "used with ARP Off and by its step key.", "a step's hint names its own note");

        // Editing.
        const float cellWidth = (float) grid.getWidth() / (float) StepSequencer::numSteps;
        const auto at = [&] (int step) { return juce::Point<float> (cellWidth * ((float) step + 0.5f), 40.0f); };
        auto& mouse = w.fixture.mouse;
        mouse.down (grid, at (8));
        check (grid.noteSlotOf (8) == NoteSlot::waiting, "a press alone changes nothing");
        const auto before = grid.createComponentSnapshot (grid.getLocalBounds());
        mouse.drag (grid, at (8).translated (0.0f, -12.0f));
        check (grid.noteSlotOf (8) == NoteSlot::edited && grid.noteShownOn (8) == 46, "dragging a note shows the step's STORED note as it moves");
        const auto during = grid.createComponentSnapshot (grid.getLocalBounds());
        juce::Rectangle<int> changed;
        for (int y = 0; y < grid.getHeight(); ++y)
            for (int x = 0; x < grid.getWidth(); ++x)
                if (before.getPixelAt (x, y) != during.getPixelAt (x, y))
                    changed = changed.isEmpty() ? juce::Rectangle<int> (x, y, 1, 1) : changed.getUnion ({ x, y, 1, 1 });
        check (! changed.isEmpty() && changed.getX() >= (int) (cellWidth * 8.0f) && changed.getRight() <= (int) (cellWidth * 9.0f) + 1
                   && changed.getBottom() <= grid.getHeight() - 26, "only that cell's note slot is drawn anew");
        mouse.up (grid, at (8).translated (0.0f, -12.0f), true);
        check (grid.noteSlotOf (8) == NoteSlot::waiting && processor.getSequencerStep (8).note == 46, "let go, the box is back and the note is set");
        mouse.down (grid, at (9), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier));
        mouse.drag (grid, at (9).translated (0.0f, -10.0f), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier));
        check (grid.noteSlotOf (9) == NoteSlot::waiting, "dragging the velocity does not show it");
        mouse.up (grid, at (9), true);
        mouse.wheel (grid, at (0), 0.1f);
        check (grid.noteSlotOf (0) == NoteSlot::edited && grid.noteShownOn (0) == 37, "a wheel notch shows it too, over the ARP note");
        const auto wheeled = juce::Time::getMillisecondCounter();
        while (grid.noteSlotOf (0) == NoteSlot::edited && juce::Time::getMillisecondCounter() - wheeled < 5000)
            pump (20);
        const auto shownFor = juce::Time::getMillisecondCounter() - wheeled;
        check (grid.noteSlotOf (0) == NoteSlot::arpNote && shownFor >= 950 && shownFor < 5000, "after a second the ARP note is back (" + juce::String (shownFor) + " ms)");

        grid.setHeldSteps (1u << 2);
        check (grid.noteSlotOf (2) == NoteSlot::own && grid.noteShownOn (2) == 38, "a step whose step key is held shows the note that key plays: its own");
        grid.setHeldSteps (0);

        // A new pass, then the keys let go.
        render (processor, 10 * sixteenth);   // 1000 samples into step 17, which is step 1 again
        pump (100);
        checkText (slots(), "nrwwrwwwwwwwwwww", "step 1 again: a new pass clears the last one's notes");
        render (processor, 512, { 60, 64, 67 }, false);
        pump (100);
        checkText (slots(), "wrwwrwwwwwwwwwww", "keys let go: no step has a note");

        // SILENT marks: none while ARP is on.
        set (processor, "chord", 10.0f);
        set (processor, "chordSteps", 1.0f);
        set (processor, "seqScale", 1.0f);
        pump (100);
        check (grid.getSilentSteps() == 0, "no step is marked SILENT while ARP is on");
        set (processor, "arp", 0.0f);
        pump (100);
        check (grid.getSilentSteps() != 0, "with ARP Off the marks are back");
        set (processor, "chord", 0.0f);
        set (processor, "chordSteps", 0.0f);
        set (processor, "seqScale", 0.0f);
        processor.setSequencerPattern (pattern);
        render (processor, 96000);
        pump (400);
        const auto pictureAgain = grid.createComponentSnapshot (grid.getLocalBounds());
        bool same = true;
        for (int y = 0; y < grid.getHeight(); ++y)
            for (int x = 0; x < grid.getWidth(); ++x)
                same = same && pictureOff.getPixelAt (x, y) == pictureAgain.getPixelAt (x, y);
        check (same && grid.hintForStep (0) == ownHint, "ARP Off: the grid and its hint are as before, to the pixel");
    }

    void enterTests (Window& w)
    {
        auto& processor = w.processor;
        std::printf ("\nENTER pauses ARP\n");
        set (processor, "arp", 1.0f);
        render (processor, sixteenth / 2, { 60, 64, 67 });
        checkText (w.line ("C: C4 E4 G4"), "C: C4 E4 G4", "ARP plays");
        check (w.grid->noteSlotOf (0) == NoteSlot::arpNote && w.mode->getAlpha() < 1.0f, "the grid shows its note, MODE is dim");
        w.enter->triggerClick();
        pump (100);
        render (processor, 512);
        pump (100);
        check (! processor.isArpOn() && w.arp->getSelectedItemIndex() == 1, "ENTER armed: ARP is paused, its menu still says Up");
        check (w.grid->noteSlotOf (0) == NoteSlot::own && w.grid->noteSlotOf (1) == NoteSlot::own, "the grid shows the steps' own notes");
        check (w.mode->getAlpha() >= 1.0f && w.mode->getTooltip().startsWith ("Layer:") && w.octaves->getAlpha() >= 1.0f, "MODE has its effect back, and its hint");
        w.letGoAndFade ({ 60, 64, 67 });
        checkText (w.line ({}), {}, "no ARP hint while it is paused");
        w.enter->triggerClick();
        pump (100);
        check (processor.isArpOn() && w.grid->noteSlotOf (0) == NoteSlot::waiting, "ENTER off: ARP is back");
        checkText (w.line (keysHint), keysHint, "and so is its hint");
        set (processor, "arp", 0.0f);
    }

    //==========================================================================
    /** --write: the running editor at 200%. */
    void writePictures (Window& w, const juce::File& folder)
    {
        auto& processor = w.processor;
        folder.createDirectory();
        const auto shoot = [&] (juce::Rectangle<int> area) { return w.ed.createComponentSnapshot (area, true, 2.0f).convertedToFormat (juce::Image::RGB); };
        const auto write = [&] (const juce::Image& image, const char* name)
        {
            const auto file = folder.getChildFile (name);
            file.deleteFile();
            juce::FileOutputStream out (file);
            check (out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out), juce::String ("wrote ") + name);
        };
        /** Plays on to `sample` in real time, so the views follow. */
        const auto playFor = [&] (int samples, std::initializer_list<int> keys)
        {
            render (processor, 512, keys);
            for (int done = 512; done < samples; done += 1536)
            {
                render (processor, juce::jmin (1536, samples - done));
                pump (32);
            }
            pump (60);
        };
        const auto stripAndHeader = [&]
        {
            const auto header = shoot ({ 822, 25, 434, 51 }), strip = shoot ({ 20, 646, 1240, 194 });
            juce::Image both (juce::Image::RGB, strip.getWidth(), header.getHeight() + 12 + strip.getHeight(), true);
            juce::Graphics g (both);
            g.drawImageAt (header, strip.getWidth() - header.getWidth(), 0);
            g.drawImageAt (strip, 0, header.getHeight() + 12);
            return both;
        };

        set (processor, "arp", 1.0f);
        pump (100);
        write (stripAndHeader(), "arp-idle.png");
        playFor (8 * sixteenth + 1500, { 48, 52, 55 });   // step 9
        write (shoot ({ 0, 0, baseWidth, baseHeight }), "arp-window.png");
        w.fixture.mouse.wheel (*w.grid, { (float) w.grid->getWidth() * 11.5f / 16.0f, 40.0f }, 0.1f);
        write (stripAndHeader(), "arp-stored.png");       // step 12, just wheeled
        w.letGoAndFade ({ 48, 52, 55 });
        for (auto* box : { w.arp, w.octaves })
        {
            const int windowsBefore = juce::Desktop::getInstance().getNumComponents();
            box->showPopup();
            if (auto* menu = waitForMenu (windowsBefore))
                write (menu->createComponentSnapshot (menu->getLocalBounds(), true, 2.0f), box == w.arp ? "arp-menu.png" : "arpoct-menu.png");
            else
                check (false, "the menu opens");
            juce::PopupMenu::dismissAllActiveMenus();
            pump (100);
        }
        set (processor, "chord", 10.0f);
        set (processor, "chordSteps", 1.0f);
        playFor (2 * sixteenth + 1500, { 57 });           // step 3
        write (stripAndHeader(), "arp-chord.png");
    }
}

int main (int argc, char* argv[])
{
    EditorFixture fixture;
    if (! fixture.open())
        return 1;
    Window window { fixture };
    if (! window.isWhole())
    {
        check (false, "the menus, the grid, the header line, MODE, STEPS and ENTER found");
        return finish();
    }
    if (argc == 3 && juce::String (argv[1]) == "--write")
    {
        writePictures (window, juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2])));
        return finish();
    }

    lineTests();
    menuTests (window);
    dimmingTests (window);
    headerTests (window);
    gridTests (window);
    enterTests (window);
    return finish();
}
