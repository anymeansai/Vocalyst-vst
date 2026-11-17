#include "AutoKeyMenu.h"
#include "../../Core/SharedKey.h"
#include "../../Core/Scales.h"

namespace vocalyst::ui
{

void showAutoKeyMenu (TuneHost& host, juce::Component& target, std::function<void()> onDone)
{
    juce::PopupMenu m;
    auto shared = sharedkey::read();
    juce::String sharedText = "Pull key from Vocalyst Auto Key";
    if (shared.valid)
        sharedText += " (" + scales::keyName (shared.key, shared.scale) + ", " + juce::String ((int) (shared.confidence * 100.f)) + "%)";
    m.addSectionHeader ("Auto Key");
    m.addItem (1, sharedText, shared.valid);
    m.addItem (2, "Link: follow Vocalyst Auto Key automatically", true, host.isAutoKeyLinked());
    m.addSeparator();
    auto est = host.inputKeyDetector().estimate();
    juce::String detText = "Detect key from this vocal";
    if (est.valid) detText += " (" + scales::keyName (est.key, est.scale) + ", " + juce::String ((int) (est.confidence * 100.f)) + "%)";
    else detText += " (listening... play some audio)";
    m.addItem (3, detText, est.valid);
    m.addItem (4, "Reset vocal key detection");
    m.addSeparator();
    m.addItem (5, "Scale: Chromatic (no key)");
    juce::Component::SafePointer<juce::Component> safe (&target);   // the host outlives its editor's components
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [safe, &host, onDone = std::move (onDone)] (int r)
    {
        if (safe == nullptr) return;
        switch (r)
        {
            case 1: host.applySharedKey(); break;
            case 2: host.setAutoKeyLinked (! host.isAutoKeyLinked()); if (host.isAutoKeyLinked()) host.applySharedKey(); break;
            case 3: { auto e = host.inputKeyDetector().estimate(); if (e.valid) host.setKey (e.key, e.scale); break; }
            case 4: host.inputKeyDetector().reset(); break;
            case 5: host.setKey (host.getKey(), scales::Chromatic); break;
            default: break;
        }
        if (onDone) onDone();
    });
}

} // namespace vocalyst::ui
