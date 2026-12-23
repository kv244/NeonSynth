// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/PresetBar.h"

namespace
{
    constexpr const char* heartOffTip = "Favourite: mark this preset, so it is listed first in the preset menu";
    constexpr const char* heartOnTip = "A favourite: click to take it out of your favourites";
    constexpr const char* heartNamelessTip = "Save the sound with SAVE to give it a name first, then it can be a favourite";
    constexpr const char* heartOutsideTip = "A preset file from outside your preset folder: save it with SAVE first, then it can be a favourite";

    /** The heart as a menu item's image: CrtLookAndFeel draws its path at the row's right, in its fill colour. */
    std::unique_ptr<juce::Drawable> heartImage()
    {
        auto image = std::make_unique<juce::DrawablePath>();
        image->setPath (PresetBar::heartPath());
        image->setFill (neon::magenta);
        image->setName ("favourite");
        return image;
    }
}

juce::Path PresetBar::heartPath()
{
    juce::Path p;
    p.startNewSubPath (0.50f, 0.93f);
    p.cubicTo (0.12f, 0.66f, 0.02f, 0.46f, 0.02f, 0.29f);
    p.cubicTo (0.02f, 0.13f, 0.15f, 0.05f, 0.27f, 0.05f);
    p.cubicTo (0.38f, 0.05f, 0.46f, 0.11f, 0.50f, 0.20f);
    p.cubicTo (0.54f, 0.11f, 0.62f, 0.05f, 0.73f, 0.05f);
    p.cubicTo (0.85f, 0.05f, 0.98f, 0.13f, 0.98f, 0.29f);
    p.cubicTo (0.98f, 0.46f, 0.88f, 0.66f, 0.50f, 0.93f);
    p.closeSubPath();
    return p;
}

void PresetBar::HeartButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    const bool enabled = isEnabled(), on = getToggleState();
    highlighted = highlighted && enabled;
    down = down && enabled;

    // The box as the bracket buttons have it: none at rest, a faint one under the mouse.
    if (highlighted || down)
    {
        const auto area = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (neon::cyan.withAlpha (down ? 0.25f : 0.10f));
        g.fillRect (area);
        g.setColour (neon::cyan.withAlpha (0.6f));
        g.drawRect (area, 1.0f);
    }

    auto heart = heartPath();
    const auto box = juce::Rectangle<float> (14.0f, 12.6f).withCentre (getLocalBounds().toFloat().getCentre());
    heart.applyTransform (heart.getTransformToScaleToFit (box, false));
    const auto stroke = [&] (juce::Colour colour, float width)
    {
        g.setColour (colour);
        g.strokePath (heart, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    if (on)
    {
        if (enabled)
        {
            stroke (neon::magenta.withAlpha (highlighted ? 0.20f : 0.12f), 4.2f);
            stroke (neon::magenta.withAlpha (highlighted ? 0.36f : 0.22f), 2.3f);
        }
        g.setColour (neon::magenta.withAlpha (enabled ? 1.0f : 0.5f));
        g.fillPath (heart);
    }
    else
    {
        if (highlighted)
            stroke (neon::cyan.withAlpha (0.09f), 3.0f);
        stroke (neon::cyan.withAlpha (! enabled ? 0.5f * 0.75f : highlighted ? 1.0f : 0.75f), 1.3f);
    }
}

PresetBar::PresetBar (PresetManager& manager, const juce::File& favouritesFolder)
    : presets (manager), favourites (favouritesFolder)
{
    for (auto* button : { &prevButton, &nextButton, &saveButton })
    {
        button->setColour (juce::TextButton::buttonColourId,  juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::textColourOffId, neon::cyan);
        button->setColour (juce::ComboBox::outlineColourId,   neon::cyan.withAlpha (0.6f));
        addAndMakeVisible (button);
    }
    prevButton.setTooltip ("Previous preset");
    nextButton.setTooltip ("Next preset");
    saveButton.setTooltip ("Save the current sound as a preset in Documents/NeonSynth/Presets");
    prevButton.onClick = [this] { step (-1); };
    nextButton.onClick = [this] { step (+1); };
    saveButton.onClick = [this] { askToSave(); };

    nameButton.onClick = [this] { showMenu(); };
    addAndMakeVisible (nameButton);

    // Added after the name, so the children 0..3 stay <, >, SAVE, the name.
    heartButton.setTitle ("Favourite");
    heartButton.setDescription ("Marks the current preset as a favourite. Favourites are listed first in the preset menu, "
                                "and the previous and next buttons can step through only them.");
    heartButton.onClick = [this] { toggleFavourite(); };
    heartButton.onHover = [this] { refresh(); };
    addAndMakeVisible (heartButton);

    presets.addChangeListener (this);
    refresh();
}

PresetBar::~PresetBar()
{
    presets.removeChangeListener (this);
}

void PresetBar::resized()
{
    // 242 x 32 in the header (272 before v1.16.5, 308 before v1.15): < (30), the heart (22, v1.17.2),
    // the name (94 since v1.17.2, 120 before), > (30), SAVE (50), 4 px between: the GRAIN tab's room
    // (Julian chose this over a 104-wide name). The widths are in Widths.
    auto r = getLocalBounds();
    prevButton.setBounds (r.removeFromLeft (Widths::step));
    r.removeFromLeft (Widths::gap);
    heartButton.setBounds (r.removeFromLeft (Widths::heart));
    r.removeFromLeft (Widths::gap);
    saveButton.setBounds (r.removeFromRight (Widths::save));
    r.removeFromRight (Widths::gap);
    nextButton.setBounds (r.removeFromRight (Widths::step));
    r.removeFromRight (Widths::gap);
    nameButton.setBounds (r);
}

juce::String PresetBar::currentKey() const
{
    if (const int program = presets.getCurrentProgramIndex(); program >= 0)
        return Favourites::factoryKey (PresetManager::getFactoryName (program));
    const auto name = presets.getCurrentName();
    if (name.isEmpty())
        return {};
    const auto folder = presets.getUserFolder();
    auto file = presets.getCurrentFile();
    if (file == juce::File())
        file = folder.getChildFile (name + PresetManager::fileExtension);   // a restored session knows only the name
    const bool inFolder = file.getParentDirectory() == folder && file.hasFileExtension (PresetManager::fileExtension)
                       && (presets.getCurrentFile() != juce::File() || file.existsAsFile());
    return inFolder ? Favourites::userKey (file.getFileNameWithoutExtension()) : juce::String();
}

std::vector<bool> PresetBar::markedPresets (const juce::Array<juce::File>& users, int& count) const
{
    std::vector<bool> marked;
    marked.reserve ((size_t) PresetManager::numFactoryPresets + (size_t) users.size());
    for (int i = 0; i < PresetManager::numFactoryPresets; ++i)
        marked.push_back (favourites.contains (Favourites::factoryKey (PresetManager::getFactoryName (i))));
    for (const auto& file : users)
        marked.push_back (favourites.contains (Favourites::userKey (file.getFileNameWithoutExtension())));
    count = (int) std::count (marked.begin(), marked.end(), true);
    return marked;
}

void PresetBar::step (int delta)
{
    favourites.reload();
    const auto users = presets.getUserPresets();
    int count = 0;
    auto marked = markedPresets (users, count);
    if (! favourites.isOnlyFavourites() || count == 0)
    {
        presets.step (delta);   // every preset (with no favourites, "Favourites only" hides nothing)
        refresh();
        return;
    }

    juce::StringArray keys;
    for (int i = 0; i < PresetManager::numFactoryPresets; ++i)
        keys.add (Favourites::factoryKey (PresetManager::getFactoryName (i)));
    for (const auto& file : users)
        keys.add (Favourites::userKey (file.getFileNameWithoutExtension()));

    // A user file that fails to load is passed over, as PresetManager::step does. The preset
    // already playing is never loaded again: as the only favourite, a reload would drop its edits.
    const int current = keys.indexOf (currentKey());
    for (int at = current, tried = 0; tried < count; ++tried)
    {
        at = Favourites::stepAmong (marked, at, delta);
        if (at < 0 || at == current)
            break;
        juce::String error;
        if (at < PresetManager::numFactoryPresets ? presets.loadFactory (at)
                                                  : presets.loadFile (users[at - PresetManager::numFactoryPresets], error))
            break;
        marked[(size_t) at] = false;
    }
    refresh();
}

juce::PopupMenu PresetBar::createMenu()
{
    favourites.reload();   // another instance may have changed the file
    juce::PopupMenu menu;
    const int current = presets.getCurrentProgramIndex();
    const auto key = currentKey();
    userFiles = presets.getUserPresets();
    if (userFiles.size() > maxUserItems)
        userFiles.removeRange (maxUserItems, userFiles.size() - maxUserItems);
    int count = 0;
    const auto marked = markedPresets (userFiles, count);
    const bool only = favourites.isOnlyFavourites();
    const bool filter = only && count > 0;   // with no favourites, nothing is hidden

    const auto item = [] (int id, const juce::String& text, bool ticked, bool favourite)
    {
        juce::PopupMenu::Item i (text);
        i.itemID = id;
        i.isTicked = ticked;
        if (favourite)
        {
            i.image = heartImage();
            i.shortcutKeyDescription = " ";   // only widens the item (JUCE measures text + "   " + this) for the heart
        }
        return i;
    };
    const auto factoryItem = [&] (int i) { return item (i + 1, PresetManager::getFactoryName (i), i == current, marked[(size_t) i]); };
    const auto userItem = [&] (int k)
    {
        const auto name = userFiles[k].getFileNameWithoutExtension();
        return item (userItemBase + k, name, Favourites::userKey (name) == key,
                     marked[(size_t) PresetManager::numFactoryPresets + (size_t) k]);
    };

    // v1.17.2: the favourites first, factory in bank order then the user's by name, and the switch.
    menu.addSectionHeader ("FAVOURITES");
    for (int i = 0; i < PresetManager::numFactoryPresets; ++i)
        if (marked[(size_t) i])
            menu.addItem (factoryItem (i));
    for (int k = 0; k < userFiles.size(); ++k)
        if (marked[(size_t) PresetManager::numFactoryPresets + (size_t) k])
            menu.addItem (userItem (k));
    if (count == 0)
        menu.addItem (-1, only ? "(none yet: all presets show)" : "(none yet: click the heart in the bar)", false);
    menu.addItem (favouritesOnlyItem, only ? "[x] Favourites only" : "[ ] Favourites only");
    menu.addSeparator();

    menu.addSectionHeader ("FACTORY");
    for (const auto& category : PresetManager::categories())
    {
        juce::PopupMenu sub;
        for (int i = 0; i < PresetManager::numFactoryPresets; ++i)
            if (PresetManager::getFactoryCategory (i) == category && (! filter || marked[(size_t) i]))
                sub.addItem (factoryItem (i));
        if (sub.getNumItems() > 0)
            menu.addSubMenu (category, sub);
    }

    menu.addSectionHeader ("USER");
    for (int k = 0; k < userFiles.size(); ++k)
        if (! filter || marked[(size_t) PresetManager::numFactoryPresets + (size_t) k])
            menu.addItem (userItem (k));
    if (userFiles.isEmpty() && ! filter)
        menu.addItem (-1, "(none yet: SAVE adds one)", false);

    menu.addSeparator();
    menu.addItem (loadFileItem, "Load a preset file...");
    menu.addItem (showFolderItem, "Show the preset folder", presets.getUserFolder().isDirectory());
    return menu;
}

void PresetBar::menuItemChosen (int id)
{
    juce::String error;
    if (id >= 1 && id <= PresetManager::numFactoryPresets)
        presets.loadFactory (id - 1);
    else if (id >= userItemBase && id < userItemBase + userFiles.size())
    {
        if (! presets.loadFile (userFiles[id - userItemBase], error))
            showProblem (error);
    }
    else if (id == loadFileItem)
        chooseFile();
    else if (id == showFolderItem)
        presets.getUserFolder().revealToUser();
    else if (id == favouritesOnlyItem)
    {
        favourites.reload();
        if (! favourites.setOnlyFavourites (! favourites.isOnlyFavourites()))
            showProblem (favouritesProblem());
    }
    refresh();
}

void PresetBar::toggleFavourite()
{
    if (const auto key = currentKey(); key.isNotEmpty() && ! favourites.toggle (key))
        showProblem (favouritesProblem());
    refresh();
}

juce::String PresetBar::favouritesProblem() const
{
    return "Could not save the favourites in " + favourites.getFile().getFullPathName();
}

void PresetBar::refresh()
{
    const auto name = presets.getCurrentName(), category = presets.getCurrentCategory();
    if (name != nameButton.name || category != nameButton.category)
    {
        nameButton.name = name;
        nameButton.category = category;
        nameButton.repaint();
    }
    const int program = presets.getCurrentProgramIndex();
    nameButton.setTooltip (program >= 0 ? name + (category.isNotEmpty() ? " (" + category + ")" : juce::String()) + ": "
                                            + PresetManager::getFactoryDescription (program)
                                        : juce::String ("Presets: click for the factory bank and your own"));

    // v1.17.2: the heart and, with "Favourites only", < and >. The file is read again each time,
    // so a change made in another instance shows here too.
    favourites.reload();
    const auto key = currentKey();
    const bool favourite = favourites.contains (key);
    heartButton.setEnabled (key.isNotEmpty());
    heartButton.setToggleState (favourite, juce::dontSendNotification);
    heartButton.setTooltip (key.isNotEmpty() ? (favourite ? heartOnTip : heartOffTip)
                                             : name.isEmpty() ? heartNamelessTip : heartOutsideTip);
    int count = 0;
    if (favourites.isOnlyFavourites())
        markedPresets (presets.getUserPresets(), count);
    prevButton.setTooltip (count > 0 ? "Previous favourite" : "Previous preset");
    nextButton.setTooltip (count > 0 ? "Next favourite" : "Next preset");
    heartButton.repaint();
}

void PresetBar::showMenu()
{
    createMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&nameButton),
                                [safe = juce::Component::SafePointer<PresetBar> (this)] (int id)
                                {
                                    if (safe != nullptr && id != 0)
                                        safe->menuItemChosen (id);
                                });
}

void PresetBar::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a NeonSynth preset", presets.getUserFolder(),
                                                   juce::String ("*") + PresetManager::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<PresetBar> (this)] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File())
                                  return;
                              juce::String error;
                              if (! safe->presets.loadFile (fc.getResult(), error))
                                  safe->showProblem (error);
                              safe->refresh();
                          });
}

namespace
{
    /** SAVE's window: a desktop window of its own, which the editor's hints do not reach, so it has its own. */
    struct SaveWindow : juce::AlertWindow
    {
        using juce::AlertWindow::AlertWindow;
        juce::TooltipWindow tooltips { this };
    };
}

void PresetBar::askToSave()
{
    auto* window = new SaveWindow ("SAVE PRESET", "Saved in " + presets.getUserFolder().getFullPathName(),
                                   juce::MessageBoxIconType::NoIcon, this);
    window->setLookAndFeel (&getLookAndFeel());
    window->addTextEditor ("name", presets.getCurrentName().isNotEmpty() ? presets.getCurrentName() : juce::String ("My preset"), "Name");
    juce::StringArray choices { "(none)" };
    choices.addArray (PresetManager::categories());
    window->addComboBox ("category", choices, "Category");
    if (auto* name = window->getTextEditor ("name"))
        name->setTooltip ("The preset's name, and its file's");
    if (auto* box = window->getComboBoxComponent ("category"))
    {
        box->setTooltip ("Category: the heading the preset is listed under in the preset menu");
        box->setSelectedItemIndex (juce::jmax (0, choices.indexOf (presets.getCurrentCategory())), juce::dontSendNotification);
    }
    window->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    if (auto* save = window->getButton ("SAVE"))
        save->setTooltip ("Save the preset (Return). It asks before replacing one of the same name");
    if (auto* cancel = window->getButton ("CANCEL"))
        cancel->setTooltip ("Close without saving (Esc)");

    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<PresetBar> (this), window] (int result)
        {
            const auto name = window->getTextEditorContents ("name").trim();
            const auto* box = window->getComboBoxComponent ("category");
            const auto category = box != nullptr && box->getSelectedItemIndex() > 0 ? box->getText() : juce::String();
            if (safe != nullptr && result == 1 && name.isNotEmpty())
                safe->saveAs (name, category);
        }), true);   // deletes the window when it closes
}

void PresetBar::saveAs (const juce::String& name, const juce::String& category)
{
    const auto file = presets.userFileFor (name);
    const auto save = [safe = juce::Component::SafePointer<PresetBar> (this), file, category]
    {
        if (safe == nullptr)
            return;
        juce::String error;
        if (! safe->presets.saveFile (file, category, error))
            safe->showProblem (error);
        safe->refresh();
    };

    if (! file.existsAsFile())
    {
        save();
        return;
    }
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                      .withTitle ("Replace preset?")
                                      .withMessage ("\"" + file.getFileNameWithoutExtension() + "\" already exists. Replace it?")
                                      .withButton (juce::MessageBoxButtonOptions ("REPLACE", 1).withPreferredAction())
                                      .withButton (juce::MessageBoxButtonOptions ("CANCEL", 0)
                                                       .withRole (juce::MessageBoxButtonRole::cancel))
                                      .withAssociatedComponent (this),
                                  [save] (int result) { if (result == 1) save(); });
}

void PresetBar::showProblem (const juce::String& error)
{
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withIconType (juce::MessageBoxIconType::WarningIcon)
                                      .withTitle ("Preset")
                                      .withMessage (error)
                                      .withButton (juce::MessageBoxButtonOptions ("OK", 0)   // Return and Escape both close it
                                                       .withPreferredAction()
                                                       .withRole (juce::MessageBoxButtonRole::cancel))
                                      .withAssociatedComponent (this),
                                  nullptr);
}
