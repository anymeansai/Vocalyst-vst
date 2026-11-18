#include "ActivationPanel.h"

namespace vocalyst::ui
{

ActivationPanel::ActivationPanel (license::Manager& m, const juce::String& productName, const juce::String& keyProductName)
    : manager (m), product (productName), keyName (keyProductName.isNotEmpty() ? keyProductName : productName)
{
    keyBox.setJustification (juce::Justification::centred);
    keyBox.setTextToShowWhenEmpty ("XXXXX-XXXXX-XXXXX-XXXXX", juce::Colours::grey);
    keyBox.setInputRestrictions (29, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789- ");
    keyBox.setSelectAllWhenFocused (true);
    keyBox.onReturnKey = [this] { submit(); };
    addAndMakeVisible (keyBox);

    activateBtn.getProperties().set ("primary", true);
    activateBtn.onClick = [this] { submit(); };
    addAndMakeVisible (activateBtn);

    // some hosts keep keyboard input for themselves: pasting must always work
    pasteBtn.setTooltip ("Paste the key from the clipboard");
    pasteBtn.onClick = [this] { keyBox.setText (juce::SystemClipboard::getTextFromClipboard().trim(), juce::dontSendNotification); };
    addAndMakeVisible (pasteBtn);

    status.setJustificationType (juce::Justification::centred);
    status.setMinimumHorizontalScale (1.f);
    addAndMakeVisible (status);

    lookAndFeelChanged();
    setVisible (false);
}

void ActivationPanel::lookAndFeelChanged()
{
    auto& t = theme();
    keyBox.setFont (fontMedium (17.f).withExtraKerningFactor (0.06f));
    keyBox.setColour (juce::TextEditor::backgroundColourId, t.metal ? juce::Colour (0xff0c0e10) : (t.light ? juce::Colours::white : juce::Colour (0xff0f1013)));
    keyBox.setColour (juce::TextEditor::textColourId, t.metal ? lcdTextColour() : t.text);
    keyBox.setColour (juce::TextEditor::outlineColourId, t.metal ? juce::Colours::black : t.border);
    keyBox.setColour (juce::TextEditor::focusedOutlineColourId, t.accent2);
    keyBox.setColour (juce::CaretComponent::caretColourId, t.metal ? lcdTextColour() : t.text);
    keyBox.applyFontToAllText (keyBox.getFont());
    status.setFont (font (12.5f));
    status.setColour (juce::Label::textColourId, statusIsError ? t.danger : t.dim);
    repaint();
}

void ActivationPanel::refresh()
{
    manager.refresh();
    updateVisibility();
}

void ActivationPanel::updateVisibility()
{
    const bool show = manager.enabled() && ! manager.unlocked();
    if (manager.enabled() && ! isTimerRunning()) startTimer (1000);
    if (show == isVisible()) return;
    setVisible (show);
    if (show) { toFront (false); setStatus ({}, false); }
}

void ActivationPanel::timerCallback()
{
    // follow activations and deactivations made in another window or the other Vocalyst plug-in
    if (busy) return;
    manager.refreshIfChanged();
    updateVisibility();
}

void ActivationPanel::setStatus (const juce::String& text, bool isError)
{
    statusIsError = isError;
    status.setColour (juce::Label::textColourId, isError ? theme().danger : theme().dim);
    status.setText (text, juce::dontSendNotification);
}

void ActivationPanel::submit()
{
    if (busy) return;
    busy = true;
    activateBtn.setEnabled (false);
    setStatus ("Contacting the server...", false);
    juce::Component::SafePointer<ActivationPanel> safe (this);
    manager.activate (keyBox.getText(), [safe] (license::Result r)
    {
        if (safe == nullptr) return;
        safe->busy = false;
        safe->activateBtn.setEnabled (true);   // never locked out: the user can always try again
        safe->setStatus (r.message, ! r.ok);
        if (r.ok) safe->refresh();
    });
}

juce::Rectangle<int> ActivationPanel::card() const
{
    return getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 40, 560), juce::jmin (getHeight() - 24, 330));
}

void ActivationPanel::paint (juce::Graphics& g)
{
    auto& t = theme();
    g.fillAll ((t.light ? juce::Colours::white : juce::Colours::black).withAlpha (t.light ? 0.72f : 0.8f));
    auto c = card();
    drawPanel (g, c.toFloat(), true);
    auto r = c.reduced (32, 26);
    drawText (g, "ACTIVATE " + product.toUpperCase(), r.removeFromTop (28), juce::Justification::centred, t.text, fontBold (20.f));
    r.removeFromTop (6);
    g.setColour (t.dim);
    g.setFont (font (13.f));
    g.drawFittedText ("Enter your " + keyName + " license key from your purchase email. You only do this once on this computer; after that the plug-in works offline. Until then, audio passes through unprocessed.",
                      r.removeFromTop (54), juce::Justification::centred, 3);
    g.setFont (font (11.5f));
    g.drawFittedText ("Each key works on 2 computers. Moving? Deactivate in Settings on the old one first.   Help: " + manager.getConfig().supportEmail,
                      c.reduced (32, 0).removeFromBottom (44).removeFromTop (20), juce::Justification::centred, 1);
}

void ActivationPanel::resized()
{
    auto r = card().reduced (32, 26);
    r.removeFromTop (28 + 6 + 54 + 10);
    auto row = r.removeFromTop (38).withSizeKeepingCentre (juce::jmin (r.getWidth(), 420), 38);
    pasteBtn.setBounds (row.removeFromRight (78).reduced (0, 3));
    row.removeFromRight (8);
    keyBox.setBounds (row);
    r.removeFromTop (12);
    activateBtn.setBounds (r.removeFromTop (36).withSizeKeepingCentre (200, 36));
    r.removeFromTop (8);
    status.setBounds (r.removeFromTop (36));
}

} // namespace vocalyst::ui
