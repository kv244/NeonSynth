// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The GRAIN page's controls (v1.16.5), opened offscreen as EditorTests does and sharing its
    helpers (tests/EditorTestHelpers.h); split from EditorTests, which is near the 50 KB limit.
    EditorTests' own loops cover the four new parameters too (each has a control with its ID
    and a hint; the knobs' wheel gesture, through pageOf()); PageTests the tab, Ctrl+4 and the
    header. Here:
      - SIZE SPREAD, PAN SPREAD, FREEZE, SCAN SYNC, the view and the stereo field are shown,
        inside the page; the switches write their parameter in one gesture and follow it; the
        knobs return to 0 on a double-click;
      - the readouts ("+-40%" with a real plus-minus sign, which Plex Mono has; "60%"; "0%");
      - HEAD and the head's tag for FREEZE ("50% held", HELD), SCAN SYNC ("50%  < 1/4") and neither;
      - SOURCE's SCAN readout with SCAN SYNC ("< 1/4", "1 bar >"), dimmed while FREEZE holds,
        and every synced text within a 7-knob slot (52 units);
      - a drag on the view moves POS in one gesture; with a cloud whose head is off POS (FREEZE after
        SCAN) it moves the head to the mouse, not POS;
      - on another source the controls are dimmed, still live, and say they act on Granular.

    Build: cmake --build build --target GrainPageTests. On Linux it needs an X display (xvfb-run).
*/
#include "EditorTestHelpers.h"
#include "DesktopWindowSupport.h"
#include "gui/GrainPage.h"

using namespace editortest;

int main()
{
    desktoptest::ignoreXErrorsLikeAJuceApplication();
    EditorFixture fixture;
    if (! fixture.open())
        return 1;
    auto& ed = *fixture.editor;

    //==========================================================================
    std::printf ("\nThe GRAIN page (v1.16.5): its controls, readouts, the head and the dimming\n");
    if (auto* grain = findType<GrainPage> (ed))
    {
        set (fixture.processor, "source", 2.0f);
        showPage (ed, 3);
        pump (100);
        juce::StringArray notShown;
        for (const auto* id : { "grSizeSpread", "grPanSpread", "grFreeze", "grScanSync", "grainView", "grainField" })
            if (auto* c = find (ed, id); c == nullptr || ! showing (*c, ed) || ! ed.getLocalArea (grain, grain->getLocalBounds()).contains (boundsIn (ed, *c)))
                notShown.add (id);
        check (notShown.isEmpty(), "SIZE SPREAD, PAN SPREAD, FREEZE, SCAN SYNC, the view and the field are shown, inside the panel"
                                       + (notShown.isEmpty() ? juce::String() : " (not: " + notShown.joinIntoString (", ") + ")"));

        for (const auto* id : { "grFreeze", "grScanSync" })
        {
            auto* button = dynamic_cast<juce::TextButton*> (find (ed, id));
            if (button == nullptr) { check (false, juce::String (id) + " is a button"); continue; }
            fixture.gestures.clear();
            button->triggerClick();
            pump();
            check (valueOf (fixture.processor, id) >= 0.5f && fixture.gestures.oneGesture (indexOf (fixture.processor, id)), juce::String (id) + ": a click switches it on, in one gesture");
            set (fixture.processor, id, 0.0f);
            check (! button->getToggleState(), juce::String (id) + ": the button follows the parameter");
        }
        for (const auto* id : { "grSizeSpread", "grPanSpread" })
            if (auto* knob = dynamic_cast<juce::Slider*> (find (ed, id)))
                check (knob->isDoubleClickReturnEnabled() && knob->getDoubleClickReturnValue() == 0.0, juce::String (id) + ": a double-click returns it to 0");

        const auto labelText = [&ed] (const juce::String& text)
        {
            std::function<bool (juce::Component&)> has = [&] (juce::Component& c)
            {
                if (auto* l = dynamic_cast<juce::Label*> (&c); l != nullptr && l->getText() == text && showing (*l, ed))
                    return true;
                for (auto* child : c.getChildren())
                    if (has (*child))
                        return true;
                return false;
            };
            pump (100);   // the readouts follow on the editor's 30 Hz timer
            return has (ed);
        };
        const auto plusMinus = juce::String (juce::CharPointer_UTF8 ("\xc2\xb1"));
        set (fixture.processor, "grSizeSpread", 40.0f);
        set (fixture.processor, "grPanSpread", 60.0f);
        check (labelText (plusMinus + "40%") && labelText ("60%"), "the readouts: SIZE SPREAD \"+-40%\" (with the plus-minus sign), PAN SPREAD \"60%\"");
        set (fixture.processor, "grSizeSpread", 0.0f);
        set (fixture.processor, "grPanSpread", 0.0f);
        check (labelText ("0%"), "and \"0%\" at 0");
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (neon::font (12.0f), plusMinus, 0.0f, 0.0f);
        check (glyphs.getNumGlyphs() == 1 && glyphs.getGlyph (0).getGlyphIndex() > 0, "Plex Mono has the plus-minus sign");

        set (fixture.processor, "grPos", 0.5f);
        set (fixture.processor, "grFreeze", 1.0f);
        pump (100);
        auto* view = findType<GrainView> (ed);
        check (grain->getHeadText() == "50% held" && view != nullptr && view->getHeadTag() == "HELD", "FREEZE: HEAD reads \"50% held\", the head is tagged HELD");
        set (fixture.processor, "grFreeze", 0.0f);
        set (fixture.processor, "grScanSync", 1.0f);
        set (fixture.processor, "grScan", -1.0f);
        pump (100);
        check (grain->getHeadText() == "50%  < 1/4" && view != nullptr && view->getHeadTag() == "< 1/4", "SCAN SYNC at SCAN -1: \"50%  < 1/4\", tagged \"< 1/4\"");
        check (labelText ("< 1/4"), "SOURCE's SCAN readout shows the note length and direction");
        set (fixture.processor, "grScan", 0.5f);
        check (labelText ("1 bar >"), "and \"1 bar >\" at +0.5");
        set (fixture.processor, "grFreeze", 1.0f);
        pump (100);
        bool dimmedScan = false;
        std::function<void (juce::Component&)> findScan = [&] (juce::Component& c)
        {
            if (auto* l = dynamic_cast<juce::Label*> (&c); l != nullptr && l->getText() == "1 bar >")
                dimmedScan = l->getAlpha() < 1.0f;
            for (auto* child : c.getChildren())
                findScan (*child);
        };
        findScan (ed);
        check (dimmedScan, "FREEZE dims SCAN's readout (set, but held)");
        set (fixture.processor, "grFreeze", 0.0f);
        set (fixture.processor, "grScanSync", 0.0f);
        set (fixture.processor, "grScan", 0.0f);
        pump (100);
        check (grain->getHeadText() == "50%" && view != nullptr && view->getHeadTag().isEmpty(), "both off: \"50%\", no tag");

        // SCAN's text with SYNC, every division both ways, fits a 7-knob slot (52 units) at Plex 12.
        float widest = 0.0f;
        juce::String widestText;
        for (int band = 0; band < 9; ++band)
            for (const float sign : { 1.0f, -1.0f })
            {
                const auto text = GrainPage::scanText (sign * (0.11f + 2.0f * (float) band / 9.0f), true);
                if (const float w = juce::GlyphArrangement::getStringWidth (neon::font (12.0f), text); w > widest) { widest = w; widestText = text; }
            }
        check (widest <= 52.0f && GrainPage::scanText (0.0f, true) == "frozen" && GrainPage::scanText (0.5f, false) == "+0.50x"
                   && GrainPage::scanText (-0.01f, true) == "< 4 bars" && GrainPage::scanText (2.0f, true) == "1/16T >",
               "SCAN's readout: frozen at 0, +0.50x unsynced, \"< 4 bars\" .. \"1/16T >\" synced; the widest (\"" + widestText + "\", "
                   + juce::String (widest, 1) + ") fits 52 units");

        // Dragging on the view moves POS, in one gesture.
        if (view != nullptr)
        {
            fixture.gestures.clear();
            fixture.mouse.down (*view, { (float) view->getWidth() * 0.25f, (float) view->getHeight() * 0.5f });
            fixture.mouse.drag (*view, { (float) view->getWidth() * 0.75f, (float) view->getHeight() * 0.5f });
            fixture.mouse.up (*view, { (float) view->getWidth() * 0.75f, (float) view->getHeight() * 0.5f }, true);
            pump();
            check (std::abs (valueOf (fixture.processor, "grPos") - 0.75f) < 0.02f && fixture.gestures.oneGesture (indexOf (fixture.processor, "grPos")),
                   "a drag on the view moves POS, in one gesture");
            set (fixture.processor, "grPos", 0.5f);

            // A cloud whose head is 0.3 past POS (a held scan offset): the head follows the mouse.
            grainview::Snapshot live;
            live.granular = true;
            live.freeze = true;
            live.position = 0.5f;
            live.head = 0.8f;
            live.headLive = true;
            view->refresh (live);
            fixture.mouse.down (*view, { (float) view->getWidth() * 0.25f, (float) view->getHeight() * 0.5f });
            const float atDown = valueOf (fixture.processor, "grPos");
            fixture.mouse.drag (*view, { (float) view->getWidth() * 0.75f, (float) view->getHeight() * 0.5f });
            const float atDrag = valueOf (fixture.processor, "grPos");
            fixture.mouse.up (*view, { (float) view->getWidth() * 0.75f, (float) view->getHeight() * 0.5f }, true);
            pump();
            check (std::abs (atDown - 0.95f) < 0.02f && std::abs (atDrag - 0.45f) < 0.02f,
                   "with the head held 0.3 past POS a drag puts the head under the mouse (POS " + juce::String (atDown, 2) + " at 25%, "
                       + juce::String (atDrag, 2) + " at 75%)");
            set (fixture.processor, "grPos", 0.5f);
        }

        // Another source: the controls dimmed (still live), their hints say what they act on.
        set (fixture.processor, "source", 0.0f);
        pump (100);
        auto* sizeKnob = dynamic_cast<juce::Slider*> (find (ed, "grSizeSpread"));
        auto* freeze = dynamic_cast<juce::TextButton*> (find (ed, "grFreeze"));
        check (sizeKnob != nullptr && freeze != nullptr && sizeKnob->getAlpha() < 1.0f && freeze->getAlpha() < 1.0f
                   && sizeKnob->getTooltip().contains ("Acts on the Granular source") && sizeKnob->isEnabled(),
               "Oscillator: the GRAIN controls dimmed, still live, their hints say they act on Granular");
        set (fixture.processor, "source", 2.0f);
        pump (100);
        check (sizeKnob != nullptr && sizeKnob->getAlpha() == 1.0f && ! sizeKnob->getTooltip().contains ("Acts on"), "Granular: lit again");

        // The GRAIN tab in the header dims with the page (still a working tab), lit only for Granular.
        auto* grainTab = dynamic_cast<juce::Button*> (find (ed, "grainPageTab"));
        check (grainTab != nullptr && grainTab->getAlpha() == 1.0f && ! grainTab->getTooltip().contains ("Dimmed"),
               "Granular: the GRAIN tab lit");
        for (const float other : { 0.0f, 1.0f, 3.0f })   // Oscillator, Sample, Random
        {
            set (fixture.processor, "source", other);
            check (grainTab != nullptr && grainTab->getAlpha() < 1.0f && grainTab->isEnabled()
                       && grainTab->getTooltip().contains ("Granular source only") && grainTab->getTooltip().contains ("Ctrl+4"),
                   "source " + juce::String ((int) other) + ": the GRAIN tab dimmed, still enabled, its hint says why");
        }
        showPage (ed, 0);
        if (grainTab != nullptr)
            grainTab->triggerClick();
        pump();
        check (grainTab != nullptr && grainTab->getToggleState() && findType<GrainPage> (ed)->isVisible(),
               "a click on the dimmed GRAIN tab still shows the page");
        set (fixture.processor, "source", 0.0f);
        showPage (ed, 0);
    }
    else check (false, "the GRAIN page found");


    return finish();
}
