// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "state/PresetManager.h"
#include "state/Favourites.h"
#include "gui/NeonStyle.h"
#include "gui/CrtTheme.h"

/**
    The preset bar in the header: [<] [heart] NAME  CATEGORY [>] [SAVE].

    Clicking the name opens the menu: the favourites and the "Favourites only" switch (v1.17.2),
    the factory bank by category, then the user's presets (Documents/NeonSynth/Presets), loading a
    preset file from anywhere, and showing the folder. < and > step through the factory presets
    and then the user's, wrapping around (only the favourites, with "Favourites only" on and at
    least one favourite). SAVE asks for a name and a category and writes the current sound into
    the user folder. The heart marks the current preset as a favourite (state/Favourites.h: one
    file shared by every instance, never the session).

    One self-contained component, so a later page layout can move it whole. It talks only to the
    PresetManager and the favourites file, and follows the manager (a session restored by the host
    included) through its change messages. Its children carry no component IDs on purpose: the bar
    is one control ("presetBar"), and EditorTests checks that no two named controls overlap,
    parents and children included. Children, in order: <, >, SAVE, the name, the heart.
*/
class PresetBar : public juce::Component,
                  private juce::ChangeListener
{
public:
    /** The favourites file's folder is Documents/NeonSynth unless a test gives its own. */
    explicit PresetBar (PresetManager& manager, const juce::File& favouritesFolder = Favourites::defaultFolder());

    ~PresetBar() override;

    void resized() override;

    /** What the name box shows now (for the tests). */
    juce::String getShownName() const       { return nameButton.name; }
    juce::String getShownCategory() const   { return nameButton.category; }

    /** Builds the preset menu (the tests read it; a click shows it). Item IDs: factory index + 1,
        user preset k at userItemBase + k (in FAVOURITES too), then the commands. A favourite
        carries the heart as its item image (CrtLookAndFeel draws it at the row's right). */
    juce::PopupMenu createMenu();

    /** < and >: every preset, or only the favourites (see Favourites::stepAmong). */
    void step (int delta);

    /** The favourites the bar reads and writes (the tests point it at a folder of their own). */
    Favourites& getFavourites()   { return favourites; }

    /** The favourites file's key of the current preset; empty if it can't be one (none loaded,
        or a file from outside the user folder). */
    juce::String currentKey() const;

    /** The heart, unit box 0..1 (y down): the bar's button and the menu items draw it. */
    static juce::Path heartPath();

    /** The parts' widths, design pixels: the one place to change them. The name takes the rest. */
    struct Widths
    {
        static constexpr int step = 30;    ///< < and >
        static constexpr int heart = 22;
        static constexpr int save = 50;    ///< SAVE (Julian may take it to 44)
        static constexpr int gap = 4;      ///< between parts
    };

    static constexpr int favouritesOnlyItem = 9003;

    /** What choosing a menu item does (also for the tests). */
    void menuItemChosen (int id);

private:
    /** The name box: the preset's name, its category on the right, a small arrow for the menu. */
    struct NameButton : juce::Button
    {
        NameButton() : juce::Button ("preset") { setTooltip ("Presets: click for the factory bank and your own"); }

        void paintButton (juce::Graphics& g, bool highlighted, bool down) override
        {
            const auto area = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (neon::displayInset);
            g.fillRect (area);
            g.setColour (neon::cyan.withAlpha (down ? 0.25f : highlighted ? 0.12f : 0.0f));
            g.fillRect (area);
            g.setColour (neon::cyan.withAlpha (highlighted ? 0.8f : 0.5f));
            g.drawRect (area, 1.0f);

            auto textArea = area.reduced (8.0f, 0.0f);
            const auto arrow = textArea.removeFromRight (10.0f);
            juce::Path p;
            p.addTriangle (arrow.getX(), arrow.getCentreY() - 2.5f, arrow.getRight(), arrow.getCentreY() - 2.5f,
                           arrow.getCentreX(), arrow.getCentreY() + 3.0f);
            g.setColour (neon::cyan.withAlpha (0.7f));
            g.fillPath (p);
            textArea.removeFromRight (4.0f);

            // v1.17.2: the category only if the whole name fits beside it; else the name alone, cut with "..".
            const auto nameFont = neon::crt::displayFont (20.0f);
            auto shown = name.isNotEmpty() ? name.toUpperCase() : juce::String ("DEFAULT");
            const auto nameWidth = juce::GlyphArrangement::getStringWidth (nameFont, shown);
            if (category.isNotEmpty())
            {
                const auto font = neon::crt::labelFont (10.0f, true);
                const auto width = juce::GlyphArrangement::getStringWidth (font, category.toUpperCase()) + 2.0f;
                if (nameWidth <= textArea.getWidth() - width - 6.0f)
                {
                    neon::crt::drawGlowText (g, category.toUpperCase(), textArea.removeFromRight (width),
                                             neon::crt::phosphorDim, font, juce::Justification::centredRight, 0.0f);
                    textArea.removeFromRight (6.0f);
                }
            }
            neon::crt::drawGlowText (g, fitted (shown, nameFont, textArea.getWidth()), textArea.withTrimmedRight (-2.0f),
                                     name.isNotEmpty() ? neon::cyan : neon::cyan.withAlpha (0.55f),
                                     nameFont, juce::Justification::centredLeft, 0.35f);
        }

        /** `text` as it fits in `width`: whole, or cut and ended with "..". The last glyph may
            reach 2 px into the gap before the arrow: VT323's advance ends in blank columns. */
        static juce::String fitted (const juce::String& text, const juce::Font& font, float width)
        {
            width += 2.0f;   // the caller draws 2 px wider than the area it measures
            if (juce::GlyphArrangement::getStringWidth (font, text) <= width)
                return text;
            for (int length = text.length() - 1; length > 0; --length)
            {
                const auto cut = text.substring (0, length).trimEnd() + " ..";
                if (juce::GlyphArrangement::getStringWidth (font, cut) <= width)
                    return cut;
            }
            return "..";
        }

        juce::String name, category;
    };

    /** The heart: an outline, filled magenta for a favourite (layout-spec.md, section 2). */
    struct HeartButton : juce::Button
    {
        HeartButton() : juce::Button ("favourite")
        {
            setToggleable (true);   // the accessibility toggle role
            setClickingTogglesState (false);
        }

        void paintButton (juce::Graphics& g, bool highlighted, bool down) override;

        void mouseEnter (const juce::MouseEvent& e) override
        {
            if (onHover != nullptr)
                onHover();   // another instance may have changed the file
            juce::Button::mouseEnter (e);
        }

        std::function<void()> onHover;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override   { refresh(); }

    void toggleFavourite();

    juce::String favouritesProblem() const;

    /** One flag per preset in menu order (factory, then `users`): is it a favourite (as last read)?
        `count` is how many are. */
    std::vector<bool> markedPresets (const juce::Array<juce::File>& users, int& count) const;

    void refresh();

    void showMenu();

    void chooseFile();

    /** SAVE: a small window asking for the name (the current one to start with) and the category. */
    void askToSave();

    void saveAs (const juce::String& name, const juce::String& category);

    void showProblem (const juce::String& error);

    static constexpr int userItemBase   = 1000;
    static constexpr int maxUserItems   = 2000;
    static constexpr int loadFileItem   = 9001;
    static constexpr int showFolderItem = 9002;

    PresetManager& presets;
    Favourites favourites;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    NameButton nameButton;
    HeartButton heartButton;
    juce::Array<juce::File> userFiles;   // as listed in the menu last shown
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBar)
};
