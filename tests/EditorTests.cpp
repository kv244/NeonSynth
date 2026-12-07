// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Editor tests: the editor is opened offscreen (never put on the desktop) and
    driven with synthetic mouse and wheel events, then checked against what the
    manual says each gesture does:

      - every parameter has a control, and each source shows the controls it should;
      - knobs and sliders move their parameter, inside one begin/end change gesture
        (so hosts record a drag as one automation edit);
      - combo boxes and buttons write their parameter, and follow it when it changes;
      - step grid: click toggles a step, drag changes its note, wheel nudges it;
      - CHOP strip: click toggles a step, a drag paints the same state across steps;
      - sample view: click sets START, dragging a loop bracket moves it, Granular moves POS
        (also where a loop bracket is hidden under it);
      - a replaced sample is freed once its notes end, and an overtaken load clears "loading...";
      - envelope view: dragging A, D or R sideways changes that time, dragging S up or down
        sets the level, each in one gesture; a double-click resets a point; a click elsewhere
        does nothing;
      - envelope tabs: AMP and FILTER show their own view and knobs (and the layout checks run
        on both), the filter envelope's view and knobs move only their own parameters, and the
        chosen tab survives closing and reopening the editor;
      - the SOURCE panel's tabs (v1.13.0): the first (named SHAPE, SAMPLE or GRAINS after the
        strip) shows the source's own knob row, RING the ring modulator's and FM's five controls
        on every source (the layout checks run on both); HZ dims with TRACK on and RATIO with it
        off, INDEX for Sample and Granular, with a hint saying why; the tab is kept like the
        envelope's; the SPECTRUM marks the carrier, and the ring's products above Nyquist in red;
      - SCOPE / SPECTRUM and the help page switch what is shown;
      - the VOICES lights: clicking light N sets Voices to N (one gesture), with its readout;
      - the right-hand column: OUTPUT on top and MODULATION below, each control inside
        its own panel; LFO SYNC swaps the rate in Hz for the note length; the readouts;
        the green LFO band under CUTOFF appears only while LFO CUTOFF is not 0; GAIN is a
        vertical fader beside the meter that a double-click returns to 0 dB;
      - every view paints at 75%, 100% and 150% for every source, with and without
        the help page, while notes play;
      - v1.16.2: MODULATION's TOUCH tab (aftertouch) in the LFO's places, kept with the session;
        CHORD's menu and the chord under the lights (dropped notes, Diatonic's key); MIDI learn:
        a right-click on a control opens the learn menu and moves nothing, the step grid and the
        help page keep their clicks, LEARN / Esc / a CC / the MiniLab map / FORGET.

    Controls are found by component ID only (a parameter's control carries the
    parameter's ID), so the tests don't depend on the layout and carry over to a
    rebuilt editor that keeps the IDs.

    v1.14.0: split in four for size; this program keeps the controls. The others:
    EditorViewTests (step grid, CHOP strip, sample view, envelopes), EditorLookTests (view
    buttons, help, SCANLINES, the CRT look, painting, state) and HarmonicsViewTests (HARMONICS,
    the aliasing marks, DRAW). The list above covers all four.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target EditorTests
    Run the resulting EditorTests executable; it exits non-zero on failure.
    On Linux it needs an X display (in CI: xvfb-run).
*/
#include "EditorTestHelpers.h"
#include "DesktopWindowSupport.h"   // v1.16.2: the MIDI learn menu opens a real window

using namespace editortest;

int main()
{
    desktoptest::ignoreXErrorsLikeAJuceApplication();
    EditorFixture fixture;
    if (! fixture.open())
        return 1;
    [[maybe_unused]] auto& processor = fixture.processor;
    [[maybe_unused]] auto& editor = fixture.editor;
    [[maybe_unused]] auto& ed = *fixture.editor;
    [[maybe_unused]] auto& gestures = fixture.gestures;
    [[maybe_unused]] auto& mouse = fixture.mouse;
    const int openedWidth = fixture.openedWidth;
    const int openedHeight = fixture.openedHeight;


    //==========================================================================
    std::printf ("Every parameter has a control\n");
    {
        juce::StringArray missing;
        for (auto* param : processor.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && find (ed, ranged->getParameterID()) == nullptr)
                missing.add (ranged->getParameterID());
        check (missing.isEmpty(), "a component with each parameter's ID" + (missing.isEmpty() ? juce::String() : " (missing: " + missing.joinIntoString (", ") + ")"));

        for (const auto* id : { "stepGrid", "sampleView", "shapeView", "adsrView", "filterAdsrView", "scopeView", "spectrumView",
                                "scopeButton", "spectrumButton", "ampEnvButton", "filterEnvButton",
                                "loadButton", "padButton", "helpButton", "helpOverlay", "meter", "lfoView", "bendBar", "wheelBar",
                                "scanlinesButton", "scanlines", "sourceTabButton", "ringTabButton" })
            check (find (ed, id) != nullptr, juce::String ("a component with ID ") + id);
    }

    //==========================================================================
    std::printf ("\nMouse-over hints\n");
    {
        // v1.13.0: Julian asked for hints on SWING and GATE, then on every control; a new
        // parameter's control without one fails here.
        for (const auto* id : { "seqSwing", "seqGate" })
        {
            auto* tip = dynamic_cast<juce::SettableTooltipClient*> (find (ed, id));
            check (tip != nullptr && tip->getTooltip().isNotEmpty(), juce::String (id) + " has a mouse-over hint");
        }
        juce::StringArray withoutHint;
        for (auto* param : processor.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                if (auto* tip = dynamic_cast<juce::SettableTooltipClient*> (find (ed, ranged->getParameterID()));
                    tip != nullptr && tip->getTooltip().isEmpty())
                    withoutHint.add (ranged->getParameterID());
        check (withoutHint.isEmpty(), "every parameter's control has a mouse-over hint"
                                          + (withoutHint.isEmpty() ? juce::String() : " (missing: " + withoutHint.joinIntoString (", ") + ")"));
    }

    //==========================================================================
    std::printf ("\nEach source shows its own controls, and nothing that is shown overlaps\n");
    for (int source = 0; source < 4; ++source)
    {
        set (processor, "source", (float) source);
        juce::StringArray wrong;
        for (const auto& c : perSource)
            if (auto* comp = find (ed, c.id); comp == nullptr || showing (*comp, ed) != c.shown[source])
                wrong.add (c.id);
        check (wrong.isEmpty(), juce::String (sourceNames[source]) + ": the right controls shown and hidden"
                                    + (wrong.isEmpty() ? juce::String() : " (wrong: " + wrong.joinIntoString (", ") + ")"));

        // v1.13.0: the RING tab shows its five controls instead of the source's own, on every source.
        showSourceTab (ed, 1);
        juce::StringArray wrongRing;
        for (const auto& c : perSource)
            if (auto* comp = find (ed, c.id); comp == nullptr || showing (*comp, ed) != isRingControl (c.id))
                if (juce::String (c.id) != "sampleView" && juce::String (c.id) != "shapeView")   // the strip stays
                    wrongRing.add (c.id);
        check (wrongRing.isEmpty(), juce::String (sourceNames[source]) + ", RING tab: its five controls shown, the source's knobs hidden"
                                        + (wrongRing.isEmpty() ? juce::String() : " (wrong: " + wrongRing.joinIntoString (", ") + ")"));
        if (auto* tab = dynamic_cast<juce::Button*> (find (ed, "sourceTabButton")))
            check (tab->getButtonText() == (source == 1 ? "SAMPLE" : source == 2 ? "GRAINS" : "SHAPE"),
                   juce::String (sourceNames[source]) + ": the first tab is named after the strip (" + tab->getButtonText() + ")");
        if (auto* index = dynamic_cast<juce::Slider*> (find (ed, "fmIndex")))
        {
            const bool reaches = source == 0 || source == 3;   // D4: FM reaches Oscillator and Random only
            check ((index->getAlpha() == 1.0f) == reaches && index->getTooltip().contains ("Sample and Granular ignore it") != reaches,
                   juce::String (sourceNames[source]) + (reaches ? ": INDEX lit" : ": INDEX dimmed, its hint says why"));
        }

        // Both envelope tabs and both source tabs: the filter envelope's knobs sit where the amp
        // envelope's do, and RING's where the source's knobs do.
        // v1.16.2: and both MODULATION tabs: TOUCH's controls sit where the LFO's do.
        for (int tab = 0; tab < 8; ++tab)
        {
            showEnvTab (ed, tab % 2);
            showSourceTab (ed, (tab / 2) % 2);
            showModTab (ed, tab / 4);
            const auto where = juce::String (sourceNames[source]) + (tab % 2 == 0 ? ", AMP tab" : ", FILTER tab") + ((tab / 2) % 2 == 0 ? "" : ", RING tab")
                             + (tab / 4 == 0 ? "" : ", TOUCH tab");

            // Overlaps among the shown, named controls (the help page covers everything on purpose).
            juce::Array<juce::Component*> shown;
            std::function<void (juce::Component&)> collect = [&] (juce::Component& c)
            {
                for (auto* child : c.getChildren())
                {
                    if (child->getComponentID().isNotEmpty() && child->getComponentID() != "helpOverlay"
                        && child->getComponentID() != "scanlines" && showing (*child, ed))
                        shown.add (child);
                    collect (*child);
                }
            };
            collect (ed);
            juce::StringArray overlaps;
            for (int i = 0; i < shown.size(); ++i)
                for (int j = i + 1; j < shown.size(); ++j)
                    if (ed.getLocalArea (shown[i], shown[i]->getLocalBounds()).intersects (ed.getLocalArea (shown[j], shown[j]->getLocalBounds())))
                        overlaps.add (shown[i]->getComponentID() + "/" + shown[j]->getComponentID());
            check (overlaps.isEmpty(), where + ": no two shown controls overlap"
                                           + (overlaps.isEmpty() ? juce::String() : " (" + overlaps.joinIntoString (", ") + ")"));

            juce::StringArray outside;
            for (auto* c : shown)
                if (! ed.getLocalBounds().contains (ed.getLocalArea (c, c->getLocalBounds())))
                    outside.add (c->getComponentID());
            check (outside.isEmpty(), where + ": every shown control lies inside the window"
                                          + (outside.isEmpty() ? juce::String() : " (" + outside.joinIntoString (", ") + ")"));
        }
        showEnvTab (ed, 0);
        showSourceTab (ed, 0);
        showModTab (ed, 0);
    }

    //==========================================================================
    std::printf ("\nThe RING tab: TRACK dims HZ or RATIO, and the SPECTRUM marks the carrier (v1.13.0)\n");
    {
        set (processor, "source", 0.0f);
        showSourceTab (ed, 1);
        auto* ratio = find (ed, "ringRatio");
        auto* hz = find (ed, "ringHz");
        set (processor, "ringTrack", 1.0f);
        pump();
        check (ratio != nullptr && hz != nullptr && ratio->getAlpha() == 1.0f && hz->getAlpha() < 1.0f, "TRACK on: RATIO lit, HZ dimmed");
        set (processor, "ringTrack", 0.0f);
        pump();
        check (ratio != nullptr && hz != nullptr && ratio->getAlpha() < 1.0f && hz->getAlpha() == 1.0f, "TRACK off: HZ lit, RATIO dimmed");
        set (processor, "ringTrack", 1.0f);
        showSourceTab (ed, 0);

        // The marks themselves (SpectrumView::aliasMarks): a saw at 2 kHz ring-modulated at 1.5x.
        SpectrumView::AliasSource a;
        a.ringShown = true;
        a.ringMix = 1.0f;
        a.waveform = PolyBlepOscillator::sawtooth;
        a.fundamentalHz = 2000.0f;
        a.carrierHz = 3000.0f;
        const auto marks = SpectrumView::aliasMarks (a, 48000.0);
        bool right = ! marks.empty();
        for (const auto& m : marks)
            right = right && m.harmonic * 2000 + 3000 > 24000 && m.harmonic * 2000 <= 24000
                          && std::abs (m.hz - SpectrumView::foldedFrequency (m.harmonic * 2000.0 + 3000.0, 48000.0)) < 1.0e-9;
        check (right && marks.size() == 2, "a 2 kHz saw at RATIO 1.5: the products of harmonics 11 and 12 fold back, and are marked ("
                                               + juce::String ((int) marks.size()) + " marks)");
        a.ringMix = 0.0f;
        check (SpectrumView::aliasMarks (a, 48000.0).empty(), "MIX 0: no products marked");

        auto* spectrumView = dynamic_cast<SpectrumView*> (find (ed, "spectrumView"));
        if (auto* spectrumButton = dynamic_cast<juce::Button*> (find (ed, "spectrumButton")))
            spectrumButton->triggerClick();
        set (processor, "ringTrack", 0.0f);
        set (processor, "ringHz", 750.0f);
        set (processor, "ringMix", 50.0f);
        pump (100);   // a few timer ticks
        check (spectrumView != nullptr && std::abs (spectrumView->getCarrierHz() - 750.0f) < 0.1f, "TRACK off, MIX 50%: the SPECTRUM marks the carrier at HZ");
        set (processor, "ringMix", 0.0f);
        pump (100);
        check (spectrumView != nullptr && spectrumView->getCarrierHz() == 0.0f, "MIX 0 and INDEX 0: no carrier marked");
        set (processor, "ringTrack", 1.0f);
        set (processor, "ringHz", 440.0f);
        if (auto* scopeButton = dynamic_cast<juce::Button*> (find (ed, "scopeButton")))
            scopeButton->triggerClick();
    }

    //==========================================================================
    std::printf ("\nThe window: opening size, limits, and legible labels\n");
    {
        const bool opensAt75  = openedWidth == baseWidth * 3 / 4 && openedHeight == baseHeight * 3 / 4;
        const bool opensAt100 = openedWidth == baseWidth && openedHeight == baseHeight;
        check (opensAt75 || opensAt100, "it opens at 75% or 100% of 1280 x 860 (opened at " + juce::String (openedWidth) + " x " + juce::String (openedHeight) + ")");

        const auto* constrainer = ed.getConstrainer();
        check (constrainer != nullptr && ed.isResizable()
                   && constrainer->getMinimumWidth() == baseWidth * 3 / 4 && constrainer->getMaximumWidth() == baseWidth * 3 / 2
                   && constrainer->getMinimumHeight() == baseHeight * 3 / 4 && constrainer->getMaximumHeight() == baseHeight * 3 / 2,
               "it resizes from 75% to 150%");

        // At 100% a font height is a pixel height: every label is 12 px or more.
        juce::StringArray small;
        std::function<void (juce::Component&)> scan = [&] (juce::Component& c)
        {
            if (auto* label = dynamic_cast<juce::Label*> (&c); label != nullptr && label->getFont().getHeight() < 12.0f)
                small.add (juce::String (label->getFont().getHeight(), 1) + " px at " + label->getBounds().toString());
            for (auto* child : c.getChildren())
                scan (*child);
        };
        scan (ed);
        check (small.isEmpty(), "every label is at least 12 px at 100%" + (small.isEmpty() ? juce::String() : " (small: " + small.joinIntoString ("; ") + ")"));
    }

    //==========================================================================
    std::printf ("\nKnobs and sliders: the wheel moves the parameter in one gesture\n");
    {
        for (auto* param : processor.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param);
            auto* slider = dynamic_cast<juce::Slider*> (find (ed, ranged->getParameterID()));
            if (slider == nullptr)
                continue;

            // Show the slider: pick a source that shows it, and the envelope tab it is on.
            for (const auto& c : perSource)
                if (ranged->getParameterID() == c.id)
                    for (int source = 0; source < 4; ++source)
                        if (c.shown[source]) { set (processor, "source", (float) source); break; }
            showEnvTab (ed, envTabOf (ranged->getParameterID()));
            showSourceTab (ed, isRingControl (ranged->getParameterID()) ? 1 : 0);   // v1.13.0
            showPage (ed, pageOf (ranged->getParameterID()));                      // v1.14.0
            showModTab (ed, modTabOf (ranged->getParameterID()));                  // v1.16.2
            set (processor, "echoSync", ranged->getParameterID() == "echoTime" ? 0.0f : 1.0f);   // v1.15.0: TIME shows with SYNC off
            pump();
            if (auto* views = dynamic_cast<juce::Button*> (find (ed, ranged->getParameterID() == "harmonics" ? "harmonicsButton" : "scopeButton")))
                views->setToggleState (true, juce::sendNotificationSync);   // v1.12.0: HARMONICS lives in its own view

            const auto id = ranged->getParameterID();
            check (showing (*slider, ed), id + ": shown");
            const float before = valueOf (processor, id);
            const auto centre = slider->getLocalBounds().getCentre().toFloat();
            gestures.clear();
            mouse.wheel (*slider, centre, 0.25f);
            if (valueOf (processor, id) == before)   // already at its maximum
                mouse.wheel (*slider, centre, -0.25f);
            const float after = valueOf (processor, id);
            check (after != before && gestures.oneGesture (indexOf (processor, id)),
                   id + ": " + juce::String (before, 3) + " -> " + juce::String (after, 3) + ", inside begin/end gestures");
            set (processor, id, before);
        }
        showEnvTab (ed, 0);
        showSourceTab (ed, 0);
        showPage (ed, 0);
        showModTab (ed, 0);
        set (processor, "echoSync", 1.0f);
    }

    //==========================================================================
    std::printf ("\nVelocity knobs (v1.16.1): each beside its destination, on its own tab, page or strip\n");
    {
        auto* ampVel = find (ed, "ampVel");
        auto* pitchVel = find (ed, "pitchVel");
        auto* feedbackVel = find (ed, "feedbackVel");
        check (ampVel != nullptr && pitchVel != nullptr && feedbackVel != nullptr, "the amp, pitch and feedback VEL controls exist");
        if (ampVel != nullptr && pitchVel != nullptr && feedbackVel != nullptr)
        {
            showEnvTab (ed, 0);
            pump();
            check (showing (*ampVel, ed) && ! showing (*pitchVel, ed), "VEL (amp) shows on the AMP tab, not VEL (pitch)");
            showEnvTab (ed, 1);
            pump();
            check (! showing (*ampVel, ed) && ! showing (*pitchVel, ed), "VEL (amp) is hidden on the FILTER tab");
            showEnvTab (ed, 2);
            pump();
            check (! showing (*ampVel, ed) && showing (*pitchVel, ed), "VEL (pitch) shows on the PITCH tab, not VEL (amp)");
            showEnvTab (ed, 0);
            pump();

            showPage (ed, 1);
            pump();
            check (showing (*feedbackVel, ed), "VEL (feedback) shows on the FEEDBACK page");
            showPage (ed, 0);
            pump();
            check (! showing (*feedbackVel, ed), "VEL (feedback) is hidden on PLAY");
        }

        // FM VEL is lit exactly where INDEX is (Oscillator and Random), and says so on the same terms.
        showSourceTab (ed, 1);
        if (auto* fmVel = find (ed, "fmVel"); fmVel != nullptr)
        {
            bool matches = true;
            for (int source = 0; source < 4; ++source)
            {
                set (processor, "source", (float) source);
                pump();
                const bool reaches = source == 0 || source == 3;
                matches = matches && ((fmVel->getAlpha() == 1.0f) == reaches);
            }
            check (matches, "FM VEL is lit on Oscillator and Random, dimmed on Sample and Granular, like INDEX");
        }
        else
        {
            check (false, "a component with ID fmVel");
        }
        showSourceTab (ed, 0);
        set (processor, "source", 0.0f);
    }

    //==========================================================================
    std::printf ("\nCombo boxes and buttons write their parameter and follow it\n");
    set (processor, "source", 0.0f);
    for (const auto* id : { "waveform", "source", "smpLoop", "seqRate", "seqMode", "lfoShape", "lfoDivision", "characterType", "chord" })
    {
        auto* combo = dynamic_cast<juce::ComboBox*> (find (ed, id));
        if (combo == nullptr) { check (false, juce::String (id) + " is a combo box"); continue; }

        const float before = valueOf (processor, id);
        const int last = combo->getNumItems() - 1;
        gestures.clear();
        combo->setSelectedItemIndex (last, juce::sendNotificationSync);
        pump();
        check (juce::roundToInt (valueOf (processor, id)) == last && gestures.oneGesture (indexOf (processor, id)),
               juce::String (id) + ": choosing \"" + combo->getItemText (last) + "\" sets the parameter, in one gesture");

        set (processor, id, 0.0f);
        check (combo->getSelectedItemIndex() == 0, juce::String (id) + ": the box follows the parameter");
        set (processor, id, before);
    }
    for (const auto* id : { "filterEnabled", "seqOn", "seqSync", "lfoSync", "ringTrack" })
    {
        auto* button = dynamic_cast<juce::Button*> (find (ed, id));
        if (button == nullptr) { check (false, juce::String (id) + " is a button"); continue; }

        const bool before = valueOf (processor, id) >= 0.5f;
        gestures.clear();
        button->triggerClick();
        pump();
        check ((valueOf (processor, id) >= 0.5f) != before && gestures.oneGesture (indexOf (processor, id)),
               juce::String (id) + ": a click flips it, in one gesture");

        set (processor, id, before ? 1.0f : 0.0f);
        check (button->getToggleState() == before, juce::String (id) + ": the button follows the parameter");
    }

    //==========================================================================
    std::printf ("\nVoice lights: a click sets how many voices can play\n");
    if (auto* leds = find (ed, "voiceCount"); leds != nullptr && parameter (processor, "voiceCount") != nullptr)
    {
        const auto light = [leds] (int n) { return juce::Point<float> ((float) leds->getWidth() * ((float) n - 0.5f) / 16.0f, (float) leds->getHeight() * 0.5f); };
        gestures.clear();
        mouse.click (*leds, light (4));
        pump();
        check (juce::roundToInt (valueOf (processor, "voiceCount")) == 4 && gestures.oneGesture (indexOf (processor, "voiceCount")),
               "clicking light 4 sets Voices to 4, in one gesture");
        check (labelShows (ed, "4 V"), "the readout says 4 V");
        mouse.click (*leds, light (1));
        pump();
        check (juce::roundToInt (valueOf (processor, "voiceCount")) == 1 && labelShows (ed, "MONO"), "light 1 sets Voices to 1, and the readout says MONO");
        mouse.click (*leds, light (16));
        pump();
        check (juce::roundToInt (valueOf (processor, "voiceCount")) == 16 && labelShows (ed, "16 V"), "light 16 sets Voices back to 16");

        // v1.13.0: a playing voice's light shows its note, name and octave.
        if (const auto* lights = dynamic_cast<const VoiceLeds*> (leds))
        {
            playNote (processor, 61, true);
            int shown = -1;
            for (int tries = 0; tries < 50 && shown < 0; ++tries)   // the lights follow on the editor's timer: wait up to 1 s, not a fixed time
            {
                pump (20);
                for (int i = 0; i < NeonSynthProcessor::numVoices; ++i)
                    if (lights->getShownNote (i) >= 0)
                        shown = lights->getShownNote (i);
            }
            check (shown == 61 && VoiceLeds::noteName (shown) == "C#4", "a played C#4 lights a voice labelled C#4");
            playNote (processor, 61, false);
        }
    }
    else check (false, "the voice lights (ID voiceCount) and the voiceCount parameter found");

    //==========================================================================
    std::printf ("\nThe right-hand column: OUTPUT and MODULATION\n");
    {
        check (rightColumn.contains (outputPanel) && rightColumn.contains (modPanel) && ! outputPanel.intersects (modPanel),
               "OUTPUT and MODULATION split the right-hand column without overlapping");

        const auto inside = [&ed] (const char* const* ids, size_t count, juce::Rectangle<int> panel)
        {
            juce::StringArray wrong;
            for (size_t i = 0; i < count; ++i)
                if (auto* c = find (ed, ids[i]); c == nullptr || ! panel.reduced (8).contains (boundsIn (ed, *c)))
                    wrong.add (ids[i]);
            return wrong;
        };
        const auto outWrong = inside (outputControls, std::size (outputControls), outputPanel);
        check (outWrong.isEmpty(), "GAIN, WIDTH, CHARACTER, its MIX and the meter lie inside OUTPUT" + (outWrong.isEmpty() ? juce::String() : " (not: " + outWrong.joinIntoString (", ") + ")"));
        // v1.16.2: the LFO / TOUCH tabs sit in the title row, 7 below the panel's top, as the envelope's tabs do.
        constexpr const char* modTitleRow[] = { "lfoTabButton", "touchTabButton" };
        const auto tabsWrong = inside (modTitleRow, std::size (modTitleRow), modPanel.withTrimmedTop (-1));
        check (tabsWrong.isEmpty(), "the LFO / TOUCH tabs lie inside MODULATION's title row" + (tabsWrong.isEmpty() ? juce::String() : " (not: " + tabsWrong.joinIntoString (", ") + ")"));
        juce::StringArray modWrong;
        for (const auto& id : inside (modControls, std::size (modControls), modPanel))
            if (! id.endsWith ("TabButton"))
                modWrong.add (id);
        check (modWrong.isEmpty(), "every MODULATION control lies inside its panel" + (modWrong.isEmpty() ? juce::String() : " (not: " + modWrong.joinIntoString (", ") + ")"));
        // v1.13.0: the approved layout shortens the meter and the fader (y 240..340) to make room for CHARACTER and MIX.
        if (auto* meter = find (ed, "meter"))
            check (meter->getHeight() >= 96, "the meter is still a usable height (" + juce::String (meter->getHeight()) + " px)");

        // GAIN is a vertical fader beside the meter, like a mixer channel strip.
        auto* fader = dynamic_cast<juce::Slider*> (find (ed, "gain"));
        auto* meter = find (ed, "meter");
        if (fader != nullptr && meter != nullptr)
        {
            const auto f = boundsIn (ed, *fader), mt = boundsIn (ed, *meter);
            check (fader->getSliderStyle() == juce::Slider::LinearVertical && f.getHeight() >= 80,
                   "GAIN is a vertical fader (" + juce::String (f.getHeight()) + " px of travel)");
            check (f.getRight() <= mt.getX() && f.getY() < mt.getBottom() && mt.getY() < f.getBottom(),
                   "the fader stands beside the meter, to its left");
            auto* gainParam = parameter (processor, "gain");
            check (fader->isDoubleClickReturnEnabled()
                       && std::abs (fader->getDoubleClickReturnValue() - gainParam->convertFrom0to1 (gainParam->getDefaultValue())) < 1.0e-4,
                   "a double-click returns the fader to its default (0 dB)");
            check (labelShows (ed, "0.0 dB"), "its readout shows 0.0 dB");
        }
        else check (false, "the gain fader and the meter found");

        // Both SYNC states: the rate in Hz or the note length, never both, and nothing overlaps.
        auto* rate = find (ed, "lfoRate");
        auto* division = find (ed, "lfoDivision");
        for (const bool sync : { false, true })
        {
            set (processor, "lfoSync", sync ? 1.0f : 0.0f);
            const auto where = juce::String (sync ? "SYNC on" : "SYNC off");
            check (rate != nullptr && division != nullptr && showing (*rate, ed) == ! sync && showing (*division, ed) == sync,
                   where + (sync ? ": the note length is shown instead of the rate" : ": the rate in Hz is shown, not the note length"));

            for (int modTab = 1; modTab >= 0; --modTab)   // v1.16.2: on TOUCH too (SYNC must not bring the rate back there)
            {
                showModTab (ed, modTab);
                juce::StringArray overlaps;
                for (size_t i = 0; i < std::size (modControls); ++i)
                    for (size_t j = i + 1; j < std::size (modControls); ++j)
                    {
                        auto* a = find (ed, modControls[i]);
                        auto* b = find (ed, modControls[j]);
                        if (a != nullptr && b != nullptr && showing (*a, ed) && showing (*b, ed) && boundsIn (ed, *a).intersects (boundsIn (ed, *b)))
                            overlaps.add (juce::String (modControls[i]) + "/" + modControls[j]);
                    }
                check (overlaps.isEmpty(), where + (modTab == 1 ? ", TOUCH tab" : ", LFO tab") + ": no two MODULATION controls overlap"
                                               + (overlaps.isEmpty() ? juce::String() : " (" + overlaps.joinIntoString (", ") + ")"));
            }

            if (sync)
            {
                set (processor, "lfoPitch", 2.0f);
                set (processor, "lfoCutoff", 1.5f);
                set (processor, "lfoAmp", 40.0f);
                set (processor, "lfoShape", 1.0f);
                pump (100);
                saveSnapshot (ed.createComponentSnapshot (modPanel, true, 1.0f), "modulation-panel-sync");
            }
        }
        set (processor, "lfoSync", 0.0f);
        pump (100);

        // Readouts, in the panel's units (depths still set from the SYNC-on pass above).
        check (labelShows (ed, "+2.00 st"), "PITCH reads +2.00 st");
        check (labelShows (ed, "+1.50 oct"), "CUTOFF reads +1.50 oct");
        check (labelShows (ed, "40%"), "AMP reads 40%");
        check (labelShows (ed, juce::String (juce::CharPointer_UTF8 ("\xc2\xb1")) + "2 st"), "BEND reads +/-2 st (the default)");
        check (labelShows (ed, "30 ct"), "VIBRATO reads 30 ct (the default)");
        check (labelShows (ed, "1.00 Hz"), "RATE reads 1.00 Hz (the default) with SYNC off");

        const auto modImage = ed.createComponentSnapshot (modPanel, true, 1.0f);
        saveSnapshot (modImage, "modulation-panel");
        check (greenPixels (modImage) > 500, "the MODULATION panel is drawn in its green");

        // The green band under CUTOFF: only while LFO CUTOFF is not 0.
        const juce::Rectangle<int> filterPanel (770, 356, 182, 274);
        const juce::Rectangle<int> band (780, 438, 162, 6);
        auto withBand = ed.createComponentSnapshot (band, true, 1.0f);
        saveSnapshot (ed.createComponentSnapshot (filterPanel, true, 1.0f), "filter-panel-lfo");
        set (processor, "lfoCutoff", 0.0f);
        pump (100);
        const auto withoutBand = ed.createComponentSnapshot (band, true, 1.0f);
        check (greenPixels (withBand) > 20 && greenPixels (withoutBand) == 0,
               "the LFO band under CUTOFF shows while LFO CUTOFF is 1.5 oct (" + juce::String (greenPixels (withBand))
                   + " green pixels) and not at 0 (" + juce::String (greenPixels (withoutBand)) + ")");

        for (const auto* id : { "lfoPitch", "lfoAmp", "lfoShape" })
            set (processor, id, parameter (processor, id)->convertFrom0to1 (parameter (processor, id)->getDefaultValue()));
    }

    //==========================================================================
    std::printf ("\nMODULATION's TOUCH tab (v1.16.2): aftertouch, kept with the session\n");
    {
        showModTab (ed, 1);
        check ((int) processor.getAPVTS().state.getProperty ("modTab", -1) == 1, "TOUCH is kept in the session (modTab 1)");
        for (const bool sync : { true, false })   // SYNC must not bring the rate or the note length back over PRESSURE
        {
            set (processor, "lfoSync", sync ? 1.0f : 0.0f);
            auto* rate = find (ed, "lfoRate");
            auto* division = find (ed, "lfoDivision");
            check (rate != nullptr && division != nullptr && ! showing (*rate, ed) && ! showing (*division, ed),
                   juce::String ("TOUCH tab, SYNC ") + (sync ? "on" : "off") + ": neither the rate nor the note length shows");
        }
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::channelPressureChange (1, 127), 0);
        processor.processBlock (buffer, midi);
        pump (100);
        check (labelShows (ed, "100%"), "full channel pressure reads 100% beside the PRESSURE bar");
        set (processor, "atCutoff", 1.5f);
        set (processor, "atVibrato", 25.0f);
        pump (100);
        check (labelShows (ed, "+1.50 oct") && labelShows (ed, "25 ct"), "AT CUTOFF reads +1.50 oct, AT VIBRATO 25 ct");
        if (auto* knob = dynamic_cast<juce::Slider*> (find (ed, "atCutoff")))
            check (knob->isDoubleClickReturnEnabled() && knob->getDoubleClickReturnValue() == 0.0, "a double-click returns AT CUTOFF to 0");
        midi.clear();
        midi.addEvent (juce::MidiMessage::channelPressureChange (1, 0), 0);
        processor.processBlock (buffer, midi);
        set (processor, "atCutoff", 0.0f);
        set (processor, "atVibrato", 0.0f);
        showModTab (ed, 0);
        check ((int) processor.getAPVTS().state.getProperty ("modTab", -1) == 0, "LFO is kept in the session (modTab 0)");
    }

    //==========================================================================
    std::printf ("\nCHORD (v1.16.2): the menu, and the chord under the voice lights\n");
    if (auto* readout = findType<ChordReadout> (ed); readout != nullptr)
    {
        const auto chordAfter = [&] (int note, const juce::String& expected)
        {
            playNote (processor, note, true);
            for (int tries = 0; tries < 50 && readout->getText() != expected; ++tries)
                pump (20);   // the readout follows on the editor's timer
            check (readout->getText() == expected, "shows \"" + expected + "\" (" + readout->getText() + ")");
            playNote (processor, note, false);
        };
        set (processor, "chord", 2.0f);   // Major
        chordAfter (60, "C: C4 E4 G4");
        set (processor, "chord", 9.0f);   // Maj7, with two voices
        set (processor, "voiceCount", 2.0f);
        chordAfter (60, "Cmaj7: C4 E4 (G4 B4 dropped: VOICES 2)");
        set (processor, "voiceCount", 16.0f);
        set (processor, "chord", 1.0f);   // Diatonic in C Major: D gives D minor
        set (processor, "seqScale", 1.0f);
        chordAfter (62, "Dm (Diatonic, C Major): D4 F4 A4");
        set (processor, "seqScale", 0.0f);
        set (processor, "chord", 0.0f);
        bool cleared = false;
        for (int tries = 0; tries < 100 && ! cleared; ++tries)
        {
            juce::AudioBuffer<float> silence (2, 512);
            juce::MidiBuffer none;
            processor.processBlock (silence, none);   // the voices' releases run on, so the lights can fade
            pump (20);
            cleared = readout->getText().isEmpty();
        }
        check (cleared, "with the keys let go the line clears once the lights have faded");
    }
    else check (false, "the chord readout found");

    //==========================================================================
    std::printf ("\nMIDI learn (v1.16.2): the right-click menu, the arm, the tags\n");
    if (auto* overlay = findType<MidiLearnOverlay> (ed); overlay != nullptr)
    {
        auto& learn = processor.getMidiLearn();
        auto* drive = find (ed, "filterDrive");
        auto* cutoff = find (ed, "cutoff");
        auto* grid = find (ed, "stepGrid");
        auto& content = *overlay->getParentComponent();   // the design grid (the offscreen editor itself is not visible)
        const auto under = [&ed, &content] (juce::Component& c, juce::ModifierKeys mods)
        {
            juce::ModifierKeys::currentModifiers = mods;   // as the peer sets them before hit-testing a press
            auto* hit = content.getComponentAt (content.getLocalPoint (&ed, boundsIn (ed, c).getCentre()));
            juce::ModifierKeys::currentModifiers = {};
            return hit;
        };
        const juce::ModifierKeys right (juce::ModifierKeys::rightButtonModifier);
        if (drive != nullptr && cutoff != nullptr && grid != nullptr)
        {
            check (under (*drive, right) == overlay && under (*cutoff, right) == overlay,
                   "a right-click on DRIVE or on the CUTOFF bar goes to the learn menu, not the control");
            check (under (*drive, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier)) == drive,
                   "a left click on DRIVE still reaches the knob");
            check (under (*grid, right) != overlay, "a right-click on the step grid still reaches it (its right-drag edits velocity)");

            const float before = valueOf (processor, "filterDrive"), cutoffBefore = valueOf (processor, "cutoff");
            const auto centre = (boundsIn (ed, *drive).getCentre() - overlay->getPosition()).toFloat();
            auto& desktop = juce::Desktop::getInstance();
            const int windowsBefore = desktop.getNumComponents();
            drive->grabKeyboardFocus();   // an open menu closes itself while no window of the program has the focus
            mouse.down (*overlay, centre, right);
            const bool opened = desktop.getNumComponents() > windowsBefore;
            mouse.up (*overlay, centre, false);
            pump();
            juce::PopupMenu::dismissAllActiveMenus();
            pump();
            check (opened, "the right-click opened a menu");
            check (valueOf (processor, "filterDrive") == before && valueOf (processor, "cutoff") == cutoffBefore,
                   "and moved nothing");

            const int index = indexOf (processor, "filterDrive");
            juce::StringArray items;
            const auto menu = overlay->menuFor (index);
            for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                items.add (it.getItem().isSeparator ? juce::String ("--") : it.getItem().text + (it.getItem().isEnabled ? "" : " (off)"));
            check (items.joinIntoString ("|") == "FILTER DRIVE: no controller (off)|LEARN|FORGET (off)|--|Load MiniLab 3 map|Forget all (0) (off)",
                   "the menu: the name and its CC, LEARN, FORGET, the MiniLab map, Forget all (" + items.joinIntoString ("|") + ")");

            overlay->perform (MidiLearnOverlay::learnItem, index);
            pump (100);   // the header follows on the editor's timer
            auto* readout = findType<ChordReadout> (ed);
            check (learn.getArmed() == index && readout != nullptr
                       && readout->getText() == "LEARN FILTER DRIVE: move a knob or fader on your controller (Esc cancels)",
                   "LEARN arms DRIVE, and the header says so");
            check (ed.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)) && learn.getArmed() < 0, "Esc cancels the arm");

            overlay->perform (MidiLearnOverlay::learnItem, index);
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 18, 64), 0);
            processor.processBlock (buffer, midi);
            pump (100);
            check (learn.getController (index) == 18 && learn.getArmed() < 0 && readout != nullptr && readout->getText().isEmpty(),
                   "the first CC (18) is learnt, and the header line clears");
            const auto learntMenu = overlay->menuFor (index);
            juce::PopupMenu::MenuItemIterator first (learntMenu);
            check (first.next() && first.getItem().text == "FILTER DRIVE: CC 18", "the menu's first line names CC 18");
            check (MidiLearnOverlay::tagArea (*drive, boundsIn (ed, *drive), 18) == juce::Rectangle<int> (893, 507, 15, 9),
                   "DRIVE's tag sits in the mouth of its ring (893, 507, 15 x 9)");
            check (MidiLearnOverlay::tagArea (*cutoff, boundsIn (ed, *cutoff), 100) == juce::Rectangle<int> (917, 412, 19, 9),
                   "a bar's tag sits in its top-right corner, 19 wide for CC 100 and up");

            overlay->perform (MidiLearnOverlay::miniLabItem, index);
            check (learn.getController (indexOf (processor, "cutoff")) == 74 && learn.getController (index) == 77,
                   "Load MiniLab 3 map: CUTOFF on CC 74, DRIVE on CC 77");
            overlay->perform (MidiLearnOverlay::forgetItem, index);
            check (learn.getController (index) < 0, "FORGET removes DRIVE's CC");
            overlay->perform (MidiLearnOverlay::forgetAllItem, index);
            check (learn.getController (indexOf (processor, "cutoff")) < 0, "Forget all removes every CC");

            // The help page sits above the overlay: any click there, right-clicks included, closes it.
            if (auto* help = dynamic_cast<juce::Button*> (find (ed, "helpButton")))
            {
                help->triggerClick();
                pump();
                check (under (*drive, right) == find (ed, "helpOverlay"), "with the help page open a right-click reaches the help page");
                help->triggerClick();
                pump();
            }
        }
        else check (false, "DRIVE, CUTOFF and the step grid found");
    }
    else check (false, "the MIDI learn overlay found");

    //==========================================================================
    std::printf ("\nStep probability (v1.16.5): Alt-drag or Ctrl-drag sets a step's chance\n");
    {
        auto* grid = dynamic_cast<StepGrid*> (find (ed, "stepGrid"));
        auto* tools = find (ed, "seqTools");
        auto* row = tools != nullptr ? dynamic_cast<PatternRow*> (tools->getParentComponent()) : nullptr;
        if (grid != nullptr && row != nullptr)
        {
            const float cellWidth = (float) grid->getWidth() / (float) StepSequencer::numSteps;
            const auto centreOf = [&] (int step) { return juce::Point<float> (cellWidth * ((float) step + 0.5f), (float) grid->getHeight() * 0.35f); };
            const auto known = StepSequencer::Step { true, 62, 100 };
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                processor.setSequencerStep (i, known);
            while (row->canUndo())
                row->undo();
            pump();
            const auto left = juce::ModifierKeys::leftButtonModifier;
            const auto alt = juce::ModifierKeys (left | juce::ModifierKeys::altModifier);
            const auto ctrl = juce::ModifierKeys (left | juce::ModifierKeys::commandModifier);   // Ctrl here, Cmd on macOS
            const auto gesture = [&] (int step, float dy, juce::ModifierKeys mods)
            {
                const auto at = centreOf (step);
                mouse.down (*grid, at, mods);
                mouse.drag (*grid, at.translated (0.0f, dy * 0.5f), mods);
                mouse.drag (*grid, at.translated (0.0f, dy), mods);
                const int tag = grid->getChanceTagStep();
                grid->mouseUp (mouse.event (*grid, at.translated (0.0f, dy), mods, true));
                return tag;
            };

            const int tagWhileDragging = gesture (2, 38.0f, alt);   // 38 px down: 100 -> 62
            auto s = processor.getSequencerStep (2);
            check (s.chance == 62 && s.on && s.note == 62 && s.velocity == 100, "Alt + drag 38 px down: the chance 100% -> 62%, nothing else changes");
            check (tagWhileDragging == 2 && grid->getChanceTagStep() == -1, "the value tag shows on the step while the gesture is held, and goes on release");
            gesture (2, -20.0f, alt);
            check (processor.getSequencerStep (2).chance == 82, "Alt + drag 20 px up: 62% -> 82%");
            gesture (2, -500.0f, alt);
            check (processor.getSequencerStep (2).chance == 100, "the chance stops at 100%");
            gesture (5, 300.0f, ctrl);
            check (processor.getSequencerStep (5).chance == 0 && processor.getSequencerStep (5).note == 62,
                   "Ctrl + drag (Cmd on macOS) does the same, for window managers that take Alt + drag: down to 0%");
            gesture (5, -10.0f, juce::ModifierKeys (alt.getRawFlags() | juce::ModifierKeys::shiftModifier));
            check (processor.getSequencerStep (5).chance == 10 && processor.getSequencerStep (5).velocity == 100, "Alt + Shift is the chance too, not the velocity");

            gesture (7, -12.0f, juce::ModifierKeys::rightButtonModifier);
            s = processor.getSequencerStep (7);
            check (s.velocity == 112 && s.chance == 100, "right-drag is still the velocity, and leaves the chance");

            mouse.down (*grid, centreOf (9), alt);
            grid->mouseUp (mouse.event (*grid, centreOf (9), alt, false));
            check (processor.getSequencerStep (9) == known, "Alt + click without a drag does nothing (no toggle)");
            mouse.click (*grid, centreOf (9));
            check (! processor.getSequencerStep (9).on, "a plain click still toggles the step");
            processor.setSequencerStep (9, known);

            juce::MouseWheelDetails notch {};
            notch.deltaY = -0.25f;
            grid->mouseWheelMove (mouse.event (*grid, centreOf (11), alt, false), notch);
            grid->mouseWheelMove (mouse.event (*grid, centreOf (11), alt, false), notch);
            check (processor.getSequencerStep (11).chance == 90 && processor.getSequencerStep (11).note == 62, "Alt + wheel: the chance -5 a notch");

            // UNDO takes back one gesture at a time.
            row->undo();
            check (processor.getSequencerStep (11).chance == 95, "UNDO takes back one Alt + wheel notch");
            row->undo();
            row->undo();
            check (processor.getSequencerStep (11).chance == 100 && processor.getSequencerStep (7).velocity == 100
                       && processor.getSequencerStep (5).chance == 10,
                   "UNDO goes back through the velocity drag, each gesture once");
            row->undo();
            check (processor.getSequencerStep (5).chance == 0, "UNDO takes back the Alt + Shift gesture as one step");

            // The fill drops with the chance; at 100% the cell is drawn as before.
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                processor.setSequencerStep (i, known);
            pump();
            const auto full = grid->createComponentSnapshot (grid->getLocalBounds());
            auto low = known;
            low.chance = 60;
            processor.setSequencerStep (1, low);
            pump();
            const auto lowered = grid->createComponentSnapshot (grid->getLocalBounds());
            const auto brightness = [] (const juce::Image& image, juce::Point<float> at) { const auto c = image.getPixelAt ((int) at.x, (int) at.y); return c.getFloatAlpha() * c.getBrightness(); };
            const juce::Point<float> nearTop (cellWidth * 1.0f + 5.0f, (float) grid->getHeight() * 0.18f);
            const juce::Point<float> nearBottom (cellWidth * 1.0f + 5.0f, (float) grid->getHeight() * 0.50f);
            const juce::Point<float> otherCell (cellWidth * 3.0f + 5.0f, (float) grid->getHeight() * 0.18f);
            std::printf ("        (brightness near the top %.3f -> %.3f, near the bottom %.3f -> %.3f)\n", (double) brightness (full, nearTop),
                         (double) brightness (lowered, nearTop), (double) brightness (full, nearBottom), (double) brightness (lowered, nearBottom));
            check (brightness (lowered, nearTop) < brightness (full, nearTop) && brightness (lowered, nearBottom) > brightness (full, nearBottom)
                       && brightness (lowered, otherCell) == brightness (full, otherCell),
                   "at 60% the step's wash fills only its lower part, a little brighter; the other cells are unchanged");
            processor.setSequencerStep (1, known);
            pump();
            const auto again = grid->createComponentSnapshot (grid->getLocalBounds());
            bool same = true;
            for (int y = 0; y < full.getHeight() && same; ++y)
                for (int x = 0; x < full.getWidth() && same; ++x)
                    same = full.getPixelAt (x, y) == again.getPixelAt (x, y);
            check (same, "back at 100% the grid is drawn exactly as before");
            check (grid->getTooltip().contains ("Alt-drag (or Ctrl-drag)"), "the grid's hint names Alt-drag and Ctrl-drag");
            while (row->canUndo())
                row->undo();
        }
        else check (false, "the step grid and the pattern row found");
    }

    std::printf ("\nLFO FEEDBACK (v1.16.5): the sixth knob on the FEEDBACK page\n");
    {
        auto* lfo = dynamic_cast<juce::Slider*> (find (ed, "lfoFeedback"));
        auto* vel = dynamic_cast<juce::Slider*> (find (ed, "feedbackVel"));
        if (lfo != nullptr && vel != nullptr)
        {
            showPage (ed, 1);
            pump();
            check (showing (*lfo, ed), "LFO shows on the FEEDBACK page");
            check (lfo->getBounds() == juce::Rectangle<int> (1160, 538, 70, 42) - Page::area.getPosition()
                       && lfo->getY() == vel->getY() && lfo->getX() > vel->getRight(),
                   "in the free sixth slot, (1160, 538), beside VEL; nothing moved");
            check (lfo->getMinimum() == -100.0 && lfo->getMaximum() == 100.0 && lfo->getDoubleClickReturnValue() == 0.0
                       && lfo->isDoubleClickReturnEnabled(), "bipolar -100..+100%, double-click returns it to 0");
            check (lfo->getTooltip().contains ("1 + LFO x this") && lfo->getTooltip().contains ("A route at 0 stays off"), "its hint says what it does");
            set (processor, "lfoFeedback", 40.0f);
            pump (100);
            bool readout = false;
            for (auto* child : lfo->getParentComponent()->getChildren())
                if (auto* label = dynamic_cast<juce::Label*> (child); label != nullptr && label->getText() == "+40%"
                        && label->getBounds() == juce::Rectangle<int> (1160, 594, 70, 14) - Page::area.getPosition())
                    readout = true;
            check (readout, "its readout under it says +40%");
            set (processor, "lfoFeedback", 0.0f);
            pump (100);
            showPage (ed, 0);
            pump();
            check (! showing (*lfo, ed), "LFO is hidden on PLAY");
        }
        else check (false, "the LFO and VEL feedback knobs found");
    }

    return finish();
}
