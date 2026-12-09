/*
  ==============================================================================

   This file is part of the JUCE framework examples.
   Copyright (c) Raw Material Software Limited

   The code included in this file is provided under the terms of the ISC license
   http://www.isc.org/downloads/software-support-policy/isc-license. Permission
   to use, copy, modify, and/or distribute this software for any purpose with or
   without fee is hereby granted provided that the above copyright notice and
   this permission notice appear in all copies.

   THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH
   REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY
   AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT,
   INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
   LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR
   OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
   PERFORMANCE OF THIS SOFTWARE.

  ==============================================================================
*/

/*******************************************************************************
 The block below describes the properties of this PIP. A PIP is a short snippet
 of code that can be read by the Projucer and used to generate a JUCE project.

 BEGIN_JUCE_PIP_METADATA

 name:             ListBoxDemo
 version:          1.0.0
 vendor:           JUCE
 website:          http://juce.com
 description:      Demonstrates vertical and horizontal ListBox layouts.

 dependencies:     juce_core, juce_events, juce_data_structures, juce_graphics,
                   juce_gui_basics
 exporters:        xcode_mac, vs2022, vs2026, linux_make, androidstudio,
                   xcode_iphone

 moduleFlags:      JUCE_STRICT_REFCOUNTEDPOINTER=1

 type:             Component
 mainClass:        ListBoxDemo

 useLocalCopy:     1

 END_JUCE_PIP_METADATA

*******************************************************************************/

#pragma once

//==============================================================================
class ListBoxDemo final : public Component,
                          private ListBoxModel
{
public:
    ListBoxDemo()
    {
        addAndMakeVisible (horizontalToggle);
        addAndMakeVisible (instructions);
        addAndMakeVisible (listBox);

        instructions.setText ("Select items, scroll, or use the arrow keys. Shift-click selects a range.",
                              dontSendNotification);
        listBox.setMultipleSelectionEnabled (true);
        listBox.setItemExtent (80);
        listBox.setOutlineThickness (1);
        listBox.setColour (ListBox::outlineColourId, Colours::grey);

        horizontalToggle.onClick = [this]
        {
            listBox.setOrientation (horizontalToggle.getToggleState() ? ListBox::Orientation::horizontal
                                                                       : ListBox::Orientation::vertical);
        };

        setSize (700, 500);
    }

    void resized() override
    {
        auto bounds = getLocalBounds().reduced (20);
        horizontalToggle.setBounds (bounds.removeFromTop (30));
        instructions.setBounds (bounds.removeFromTop (50));
        listBox.setBounds (bounds);
    }

private:
    int getNumRows() override { return 30; }

    void paintListBoxItem (int row, Graphics& g, int width, int height, bool selected) override
    {
        if (! isPositiveAndBelow (row, getNumRows()))
            return;

        const auto bounds = Rectangle<int> (width, height).reduced (3);
        g.setColour (selected ? Colours::cornflowerblue
                              : Colours::grey.withAlpha (row % 2 == 0 ? 0.2f : 0.1f));
        g.fillRect (bounds);
        g.setColour (selected ? Colours::black : listBox.findColour (ListBox::textColourId));
        g.setFont (18.0f);
        g.drawText ("Item " + String (row + 1), bounds, Justification::centred);
    }

    ToggleButton horizontalToggle { "Horizontal layout" };
    Label instructions;
    ListBox listBox { "Items", this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ListBoxDemo)
};
