#include "UpdateBanner.h"

namespace vocalyst::ui
{

UpdateBanner::UpdateBanner (const juce::String& productId, const juce::String& currentVersion)
    : checker (productId, currentVersion)
{
    text.setJustificationType (juce::Justification::centredLeft);
    text.setMinimumHorizontalScale (0.8f);
    text.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (text);

    downloadBtn.getProperties().set ("primary", true);
    downloadBtn.setTooltip ("Open the download page in your browser");
    downloadBtn.onClick = [this]
    {
        const auto url = info.urlForThisPlatform();
        if (url.isNotEmpty()) juce::URL (url).launchInDefaultBrowser();
    };
    addAndMakeVisible (downloadBtn);

    closeBtn.getProperties().set ("ghost", true);
    closeBtn.setTooltip ("Hide this until the next version");
    closeBtn.onClick = [this]
    {
        checker.dismiss (info.latestVersion);   // never shown again for this version
        setVisible (false);
    };
    addAndMakeVisible (closeBtn);

    lookAndFeelChanged();
    setVisible (false);
    startTimer (1500);   // shortly after the editor opens, never during construction
}

void UpdateBanner::timerCallback()
{
    stopTimer();
    juce::Component::SafePointer<UpdateBanner> safe (this);
    checker.start ([safe] (const update::Info& i) { if (safe != nullptr) safe->show (i); });
}

void UpdateBanner::show (const update::Info& i)
{
    info = i;
    text.setText (i.text(), juce::dontSendNotification);
    downloadBtn.setVisible (i.urlForThisPlatform().isNotEmpty());
    place();
    setVisible (true);   // added before Settings and the activation window, so it stays below them
}

void UpdateBanner::setAnchor (int right, int bottom)
{
    anchorRight = right; anchorBottom = bottom;
    place();
}

void UpdateBanner::place()
{
    int w = preferredWidth();
    if (auto* p = getParentComponent()) w = juce::jmin (w, p->getWidth() - 32);
    setBounds (anchorRight - w, anchorBottom - height, w, height);
}

int UpdateBanner::preferredWidth() const
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (text.getFont(), text.getText(), 0.f, 0.f);
    return (int) ga.getBoundingBox (0, -1, true).getWidth() + 40 + (downloadBtn.isVisible() ? 104 : 0) + 36;
}

void UpdateBanner::lookAndFeelChanged()
{
    text.setFont (font (13.f, true));
    text.setColour (juce::Label::textColourId, theme().text);
    repaint();
}

void UpdateBanner::paint (juce::Graphics& g)
{
    auto& t = theme();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (t.light ? 0.10f : 0.35f));
    g.fillRoundedRectangle (r.translated (0.f, 2.f), t.pillRadius + 2.f);
    g.setColour (t.metal ? t.surface2 : t.surface);
    g.fillRoundedRectangle (r, t.pillRadius + 2.f);
    g.setColour (t.border);
    g.drawRoundedRectangle (r, t.pillRadius + 2.f, 1.f);
    g.setColour (t.accent);
    g.fillEllipse (14.f, getHeight() * 0.5f - 4.f, 8.f, 8.f);
}

void UpdateBanner::resized()
{
    auto r = getLocalBounds().reduced (6, 6);
    closeBtn.setBounds (r.removeFromRight (28));
    r.removeFromRight (6);
    if (downloadBtn.isVisible()) { downloadBtn.setBounds (r.removeFromRight (98)); r.removeFromRight (8); }
    r.removeFromLeft (24);
    text.setBounds (r);
}

} // namespace vocalyst::ui
