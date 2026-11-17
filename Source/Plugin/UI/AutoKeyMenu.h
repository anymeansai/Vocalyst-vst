#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../TuneHost.h"

namespace vocalyst::ui
{
    // The AUTO KEY popup: pull / link the key from Vocalyst Auto Key, or detect it from the vocal itself.
    // onDone runs after a choice, only if the target component still exists.
    void showAutoKeyMenu (TuneHost& host, juce::Component& target, std::function<void()> onDone);
}
