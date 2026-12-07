// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// MIDI learn's menu and marks (v1.16.2): see MidiLearnOverlay.h.

#include "gui/MidiLearnOverlay.h"
#include "gui/CrtFrame.h"
#include "plugin/MidiLearn.h"

namespace
{
    constexpr juce::uint32 armTimeoutMs = 10000;   // an arm nobody answers gives up, so a stray CC later learns nothing
    constexpr juce::uint32 blinkMs = 250;          // 2 Hz: on 250 ms, off 250 ms
    constexpr int tagHeight = 9;
}

MidiLearnOverlay::MidiLearnOverlay (NeonSynthProcessor& p, juce::Component& contentToCover)
    : synthProcessor (p), content (contentToCover)
{
    setInterceptsMouseClicks (true, false);
    const auto& params = p.getParameters();
    for (int i = 0; i < params.size(); ++i)
        if (const auto* withId = dynamic_cast<const juce::AudioProcessorParameterWithID*> (params[i]))
            indexById[withId->paramID] = i;
}

//==============================================================================
int MidiLearnOverlay::parameterIndexOf (const juce::Component& c) const
{
    const auto found = indexById.find (c.getComponentID());
    return found != indexById.end() ? found->second : -1;
}

juce::Component* MidiLearnOverlay::learnableAt (juce::Point<int> contentPoint)
{
    // Looks under this overlay: hitTest() must say no while content searches its children.
    const juce::ScopedValueSetter<bool> under (searching, true);
    for (auto* c = content.getComponentAt (contentPoint); c != nullptr && c != &content; c = c->getParentComponent())
        if (parameterIndexOf (*c) >= 0)
            return c;
    return nullptr;
}

bool MidiLearnOverlay::hitTest (int x, int y)
{
    if (searching || ! juce::ModifierKeys::currentModifiers.isPopupMenu())
        return false;
    return learnableAt (getBounds().getPosition() + juce::Point<int> (x, y)) != nullptr;
}

void MidiLearnOverlay::mouseDown (const juce::MouseEvent& e)
{
    auto* control = learnableAt (e.getPosition() + getPosition());
    if (control == nullptr)
        return;
    const int index = parameterIndexOf (*control);
    synthProcessor.getMidiLearn().cancel();   // a second right-click gives up the arm; LEARN in the menu arms again

    auto menu = menuFor (index);
    menu.setLookAndFeel (&getLookAndFeel());
    // At the pointer, from the event (not the desktop's mouse), sized by this component's scale.
    const auto at = localAreaToGlobal (juce::Rectangle<int> (e.getPosition(), e.getPosition() + juce::Point<int> (1, 1)));
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (at),
                        [safe = juce::Component::SafePointer<MidiLearnOverlay> (this), index] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->perform (result, index);
                        });
}

juce::PopupMenu MidiLearnOverlay::menuFor (int parameterIndex)
{
    const int controller = synthProcessor.getMidiLearn().getController (parameterIndex);
    const int mapped = mappedCount();
    juce::PopupMenu menu;
    menu.addItem (1, shortName (parameterIndex) + ": " + (controller >= 0 ? "CC " + juce::String (controller) : juce::String ("no controller")),
                  false, false);
    menu.addItem (learnItem, "LEARN");
    menu.addItem (forgetItem, "FORGET", controller >= 0);
    menu.addSeparator();
    menu.addItem (miniLabItem, "Load MiniLab 3 map");
    menu.addItem (forgetAllItem, "Forget all (" + juce::String (mapped) + ")", mapped > 0);
    return menu;
}

void MidiLearnOverlay::perform (int menuItem, int parameterIndex)
{
    auto& learn = synthProcessor.getMidiLearn();
    switch (menuItem)
    {
        case learnItem:     learn.arm (parameterIndex); break;
        case forgetItem:    learn.forget (parameterIndex); break;
        case miniLabItem:   learn.loadMiniLab3Map(); break;
        case forgetAllItem: learn.forgetAll(); break;
        default:            return;
    }
    tick();   // the marks and the status line now, not on the next timer tick
}

bool MidiLearnOverlay::cancelArm()
{
    auto& learn = synthProcessor.getMidiLearn();
    if (learn.getArmed() < 0)
        return false;
    learn.cancel();
    tick();
    return true;
}

//==============================================================================
juce::String MidiLearnOverlay::tick()
{
    auto& learn = synthProcessor.getMidiLearn();
    learn.syncToState();   // a mapping learnt on the audio thread goes into the session

    const auto now = juce::Time::getMillisecondCounter();
    int armed = learn.getArmed();
    if (armed >= 0 && armed == lastArmed && now - armedSince > armTimeoutMs)
    {
        learn.cancel();
        armed = -1;
    }
    if (armed != lastArmed)
    {
        if (lastArmed >= 0)
            repaint (armedArea (lastArmed));
        lastArmed = armed;
        armedSince = now;
        blinkOn = true;
        if (armed >= 0)
            repaint (armedArea (armed));
    }
    else if (armed >= 0)
    {
        if (const bool on = ((now - armedSince) / blinkMs) % 2 == 0; on != blinkOn)
        {
            blinkOn = on;
            repaint (armedArea (armed));
        }
    }

    if (const int change = learn.getChangeCount(); change != lastChange)
    {
        lastChange = change;
        repaint();   // tags may have come or gone anywhere (the MiniLab map sets twelve)
    }

    return armed >= 0 ? "LEARN " + shortName (armed) + ": move a knob or fader on your controller (Esc cancels)" : juce::String();
}

//==============================================================================
void MidiLearnOverlay::findLearnables()
{
    if (std::exchange (searched, true))
        return;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        for (auto* child : c.getChildren())
        {
            if (child == this)
                continue;
            if (const int index = parameterIndexOf (*child); index >= 0)
                learnables.push_back ({ index, child });
            walk (*child);
        }
    };
    walk (content);
}

bool MidiLearnOverlay::isShownInContent (const juce::Component& c) const
{
    // Not isShowing(): that needs a desktop window, and the editor tests render offscreen.
    for (auto* p = &c; p != nullptr && p != &content; p = p->getParentComponent())
        if (! p->isVisible())
            return false;
    return true;
}

juce::Component* MidiLearnOverlay::shownControlFor (int parameterIndex)
{
    findLearnables();
    for (const auto& l : learnables)
        if (l.index == parameterIndex && isShownInContent (*l.control))
            return l.control;
    return nullptr;
}

juce::Rectangle<int> MidiLearnOverlay::boundsOf (const juce::Component& c) const
{
    return content.getLocalArea (&c, c.getLocalBounds()) - getPosition();
}

juce::Rectangle<int> MidiLearnOverlay::armedArea (int parameterIndex)
{
    if (auto* c = shownControlFor (parameterIndex))
        return boundsOf (*c).expanded (4);
    return {};
}

juce::Rectangle<int> MidiLearnOverlay::tagArea (const juce::Component& control, juce::Rectangle<int> b, int controller)
{
    const int width = controller >= 100 ? 19 : 15;
    if (auto* slider = dynamic_cast<const juce::Slider*> (&control); slider != nullptr && slider->isRotary())
        return { b.getX() + (b.getWidth() - width) / 2, b.getBottom() - tagHeight, width, tagHeight };   // the ring's open mouth
    return { b.getRight() - width, b.getY(), width, tagHeight };   // a bar, button or menu: its top-right corner
}

juce::Colour MidiLearnOverlay::hueOf (const juce::Component& c)
{
    // The control's own hue, so a tag belongs to its panel (magenta FILTER, green MODULATION ...).
    if (auto* s = dynamic_cast<const juce::Slider*> (&c))
        return s->findColour (s->isRotary() ? juce::Slider::rotarySliderFillColourId : juce::Slider::thumbColourId).withAlpha (1.0f);
    if (auto* b = dynamic_cast<const juce::ToggleButton*> (&c))
        return b->findColour (juce::ToggleButton::tickColourId).withAlpha (1.0f);
    if (auto* b = dynamic_cast<const juce::TextButton*> (&c))
        return b->findColour (juce::TextButton::textColourOnId).withAlpha (1.0f);
    if (auto* box = dynamic_cast<const juce::ComboBox*> (&c))
        return box->findColour (juce::ComboBox::outlineColourId).withAlpha (1.0f);
    return neon::cyan;
}

juce::String MidiLearnOverlay::shortName (int parameterIndex) const
{
    const auto& params = synthProcessor.getParameters();
    return juce::isPositiveAndBelow (parameterIndex, params.size()) ? params[parameterIndex]->getName (32).toUpperCase() : juce::String();
}

int MidiLearnOverlay::mappedCount() const
{
    int count = 0;
    for (int i = 0; i < synthProcessor.getParameters().size(); ++i)
        count += synthProcessor.getMidiLearn().getController (i) >= 0 ? 1 : 0;
    return count;
}

//==============================================================================
void MidiLearnOverlay::paint (juce::Graphics& g)
{
    const auto& learn = synthProcessor.getMidiLearn();
    const int armed = learn.getArmed();
    findLearnables();
    const auto clip = g.getClipBounds();
    const auto tagFont = neon::font (8.5f, true);

    for (const auto& l : learnables)
    {
        const int controller = learn.getController (l.index);
        const bool isArmed = l.index == armed;
        if ((controller < 0 && ! isArmed) || ! isShownInContent (*l.control))
            continue;
        const auto b = boundsOf (*l.control);
        if (! b.expanded (4).intersects (clip))
            continue;   // the overlay repaints with every control under it: only draw what is in the way

        const auto tag = tagArea (*l.control, b, isArmed ? 0 : controller).toFloat();
        if (isArmed)
        {
            if (blinkOn)
            {
                // Dashed, 2 outside the left, top and right, ending 1 above the bottom (the label is below).
                const float left = (float) b.getX() - 2.0f, right = (float) b.getRight() + 2.0f;
                const float top = (float) b.getY() - 2.0f, bottom = (float) b.getBottom() - 1.0f;
                juce::Path edge, dashed;
                edge.startNewSubPath (left, bottom);
                edge.lineTo (left, top);
                edge.lineTo (right, top);
                edge.lineTo (right, bottom);
                const float dashes[] = { 4.0f, 3.0f };
                juce::PathStrokeType (1.0f).createDashedStroke (dashed, edge, dashes, 2);
                g.setColour (neon::crt::phosphor);
                g.fillPath (dashed);
            }
            g.setColour (neon::crt::phosphor.withAlpha (0.9f));
            g.fillRect (tag);
            g.setColour (neon::crt::screenEdge);
            g.setFont (tagFont);
            g.drawText ("?", tag, juce::Justification::centred, false);
            continue;
        }

        const auto hue = hueOf (*l.control);
        g.setColour (neon::displayInset.withAlpha (0.92f));
        g.fillRect (tag);
        g.setColour (hue.withAlpha (0.8f));
        g.drawRect (tag, 1.0f);
        neon::crt::drawGlowText (g, juce::String (controller), tag, neon::crt::frame::lit (hue), tagFont,
                                 juce::Justification::centred, 0.3f);
    }
}
