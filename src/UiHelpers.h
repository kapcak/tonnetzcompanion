#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace tonnetz
{
// ComboBoxAttachment does not create items; fill them with ids 1..N.
inline void populateComboBox (juce::ComboBox& box, const juce::StringArray& items)
{
    box.clear (juce::dontSendNotification);

    for (int i = 0; i < items.size(); ++i)
        box.addItem (items[i], i + 1);
}
}
