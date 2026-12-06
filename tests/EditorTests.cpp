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
        the help page, while notes play.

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

using namespace editortest;

int main()
{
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
        for (int tab = 0; tab < 4; ++tab)
        {
            showEnvTab (ed, tab % 2);
            showSourceTab (ed, tab / 2);
            const auto where = juce::String (sourceNames[source]) + (tab % 2 == 0 ? ", AMP tab" : ", FILTER tab") + (tab / 2 == 0 ? "" : ", RING tab");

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
    for (const auto* id : { "waveform", "source", "smpLoop", "seqRate", "seqMode", "lfoShape", "lfoDivision", "characterType" })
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
        const auto modWrong = inside (modControls, std::size (modControls), modPanel);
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

            juce::StringArray overlaps;
            for (size_t i = 0; i < std::size (modControls); ++i)
                for (size_t j = i + 1; j < std::size (modControls); ++j)
                {
                    auto* a = find (ed, modControls[i]);
                    auto* b = find (ed, modControls[j]);
                    if (a != nullptr && b != nullptr && showing (*a, ed) && showing (*b, ed) && boundsIn (ed, *a).intersects (boundsIn (ed, *b)))
                        overlaps.add (juce::String (modControls[i]) + "/" + modControls[j]);
                }
            check (overlaps.isEmpty(), where + ": no two MODULATION controls overlap" + (overlaps.isEmpty() ? juce::String() : " (" + overlaps.joinIntoString (", ") + ")"));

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

    return finish();
}
