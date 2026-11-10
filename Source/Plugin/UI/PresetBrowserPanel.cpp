#include "PresetBrowserPanel.h"

namespace vocalyst::ui
{

PresetBrowserPanel::PresetBrowserPanel (VocalystProcessor& p) : processor (p)
{
    for (auto* b : { &catMain, &catAdlib, &catUser }) { b->getProperties().set ("segment", true); addAndMakeVisible (b); }
    catMain.onClick  = [this] { setCategory (MainVocal); };
    catAdlib.onClick = [this] { setCategory (Adlib); };
    catUser.onClick  = [this] { setCategory (User); };

    addAndMakeVisible (saveBtn); addAndMakeVisible (deleteBtn); addAndMakeVisible (folderBtn); addAndMakeVisible (newBtn);
    newBtn.getProperties().set ("primary", true);
    newBtn.onClick = [this] { const int i = presets::indexOf ("Init - Empty"); if (i >= 0) { processor.loadFactoryPreset (i); setCategory (MainVocal); } };
    saveBtn.onClick = [this] { saveUserPreset(); };
    deleteBtn.onClick = [this] { deleteUserPreset(); };
    folderBtn.onClick = [] { sharedkey::presetsDirectory().revealToUser(); };

    addAndMakeVisible (title);
    description.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (description);
    lookAndFeelChanged();

    genreBox.setModel (&genreModel);
    genreBox.setRowHeight (30);
    presetBox.setModel (&presetModel);
    presetBox.setRowHeight (44);
    addAndMakeVisible (genreBox);
    addAndMakeVisible (presetBox);

    refreshUserPresets();
    const bool adlib = (bool) processor.getUiProperty ("presetAdlib", false);
    setCategory (adlib ? Adlib : MainVocal);
    processor.addVocalystListener (this);
}

PresetBrowserPanel::~PresetBrowserPanel() { processor.removeVocalystListener (this); }

void PresetBrowserPanel::lookAndFeelChanged()
{
    auto& t = theme();
    title.setFont (fontLabel (12.f));
    title.getProperties().set ("section", true);
    title.setColour (juce::Label::textColourId, t.dim);
    description.setFont (font (13.f));
    description.setColour (juce::Label::textColourId, t.dim);
    genreBox.repaint(); presetBox.repaint();
    repaint();
}

void PresetBrowserPanel::refreshUserPresets()
{
    userPresets.clear(); userFiles.clear();
    for (auto& f : sharedkey::presetsDirectory().findChildFiles (juce::File::findFiles, false, "*" + presets::fileExtension()))
    {
        bool ok = false;
        auto pr = Preset::fromJsonString (f.loadFileAsString(), &ok);
        if (ok) { userPresets.push_back (pr); userFiles.push_back (f); }
    }
    if (category == User) { rebuildGenres(); }
}

void PresetBrowserPanel::setCategory (int c)
{
    category = c;
    catMain.setActive (c == MainVocal); catAdlib.setActive (c == Adlib); catUser.setActive (c == User);
    deleteBtn.setVisible (c == User);
    rebuildGenres();
}

void PresetBrowserPanel::rebuildGenres()
{
    genreList.clear();
    genreList.add ("All");
    if (category == User)
    {
        for (auto& p : userPresets) if (p.genre.isNotEmpty() && ! genreList.contains (p.genre)) genreList.add (p.genre);
    }
    else
        genreList.addArray (presets::genres (category == Adlib));
    genreBox.updateContent();
    genreBox.selectRow (0, false, true);
    rebuildVisible();
}

void PresetBrowserPanel::rebuildVisible()
{
    visible.clear(); visibleUserIndex.clear();
    const int row = genreBox.getSelectedRow();
    const juce::String genre = row > 0 && row < genreList.size() ? genreList[row] : juce::String();
    if (category == User)
    {
        for (int i = 0; i < (int) userPresets.size(); ++i)
            if (genre.isEmpty() || userPresets[(size_t) i].genre == genre) { visible.push_back (&userPresets[(size_t) i]); visibleUserIndex.push_back (i); }
    }
    else
    {
        for (auto& p : presets::factory())
            if (p.adlib == (category == Adlib) && (genre.isEmpty() || p.genre == genre)) { visible.push_back (&p); visibleUserIndex.push_back (-1); }
    }
    title.setText (juce::String ((int) visible.size()) + (category == Adlib ? " AD-LIB PRESETS" : category == User ? " USER PRESETS" : " MAIN VOCAL PRESETS"), juce::dontSendNotification);
    presetBox.updateContent();
    presetChanged();
}

void PresetBrowserPanel::presetChanged()
{
    const auto name = processor.getCurrentPresetName();
    int sel = -1;
    for (int i = 0; i < (int) visible.size(); ++i) if (visible[(size_t) i]->name == name) sel = i;
    if (sel >= 0) presetBox.selectRow (sel, true, true); else presetBox.deselectAllRows();
    if (sel >= 0) description.setText (visible[(size_t) sel]->description, juce::dontSendNotification);
    else description.setText (category == User ? "Your saved presets live in Documents/Vocalyst/Presets." : "Click a preset to load it. Every preset is a full chain you can edit in the MIX tab.", juce::dontSendNotification);
    presetBox.repaint();
}

void PresetBrowserPanel::loadVisible (int row)
{
    if (row < 0 || row >= (int) visible.size()) return;
    processor.loadPreset (*visible[(size_t) row]);
}

void PresetBrowserPanel::saveUserPreset()
{
    auto* w = new juce::AlertWindow ("Save user preset", "Give your chain a name.", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", processor.getCurrentPresetName().replace (" *", ""), "Name");
    w->addTextEditor ("genre", processor.getUiProperty ("presetGenre", "Custom").toString(), "Genre");
    w->addTextEditor ("desc", "", "Description");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PresetBrowserPanel> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        auto* self = safe.getComponent();
        auto& proc = self->processor;
        const auto name = w->getTextEditorContents ("name").trim();
        if (name.isEmpty()) return;
        auto preset = proc.captureCurrentPreset (name, w->getTextEditorContents ("genre").trim(), w->getTextEditorContents ("desc").trim(),
                                                      juce::SystemStats::getFullUserName(), (bool) proc.getUiProperty ("presetAdlib", false));
        auto file = sharedkey::presetsDirectory().getChildFile (juce::File::createLegalFileName (name) + presets::fileExtension());
        file.replaceWithText (preset.toJsonString());
        proc.setUiProperty ("presetName", name);
        self->refreshUserPresets();
        self->setCategory (User);
    }), true);
}

void PresetBrowserPanel::deleteUserPreset()
{
    const int row = presetBox.getSelectedRow();
    if (category != User || row < 0 || row >= (int) visibleUserIndex.size()) return;
    const int idx = visibleUserIndex[(size_t) row];
    if (idx < 0 || idx >= (int) userFiles.size()) return;
    userFiles[(size_t) idx].deleteFile();
    refreshUserPresets();
    rebuildGenres();
}

void PresetBrowserPanel::GenreModel::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= owner.genreList.size()) return;
    auto& t = theme();
    auto r = juce::Rectangle<int> (0, 0, w, h).reduced (6, 2);
    const float rad = juce::jmin (t.pillRadius, (float) r.getHeight() * 0.5f);
    if (selected) { g.setColour (t.accent); g.fillRoundedRectangle (r.toFloat(), rad); }
    g.setColour (selected ? t.onAccent : t.dim);
    g.setFont (font (13.f, selected));
    g.drawText (owner.genreList[row], r.reduced (12, 0), juce::Justification::centredLeft);
}

void PresetBrowserPanel::PresetModel::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) owner.visible.size()) return;
    auto& t = theme();
    auto& p = *owner.visible[(size_t) row];
    auto r = juce::Rectangle<int> (0, 0, w, h).reduced (6, 2);
    const float rad = juce::jmin (t.tileRadius, 10.f);
    if (t.metal && ! selected)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe9ebee), 0.f, (float) r.getY(), juce::Colour (0xffd3d6da), 0.f, (float) r.getBottom(), false));
        g.fillRoundedRectangle (r.toFloat(), rad);
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), rad, 1.f);
    }
    else
    {
        g.setColour (selected ? t.accent : t.surface2);
        g.fillRoundedRectangle (r.toFloat(), rad);
        if (! selected && t.light) { g.setColour (t.border); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), rad, 1.f); }
    }
    const juce::Colour main = selected ? t.onAccent : t.text, dim = selected ? t.onAccent.withAlpha (0.75f) : t.dim;
    auto inner = r.reduced (14, 4);
    g.setColour (main);
    g.setFont (font (13.5f, true));
    g.drawText (p.name, inner.removeFromTop (inner.getHeight() / 2 + 2), juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (font (11.5f));
    juce::String sub = p.description;
    if (p.author.isNotEmpty() && p.author != "Vocalyst") sub = "by " + p.author + "  -  " + sub;
    g.drawText (sub, inner.withTrimmedRight (70), juce::Justification::centredLeft);
    // chain length chip
    auto chip = r.removeFromRight (66).reduced (8, 11);
    g.setColour (selected ? t.onAccent.withAlpha (0.18f) : (t.metal ? juce::Colours::black.withAlpha (0.12f) : t.border));
    g.fillRoundedRectangle (chip.toFloat(), (float) chip.getHeight() * 0.5f);
    g.setColour (dim);
    g.setFont (fontLabel (10.5f));
    g.drawText (juce::String ((int) p.chain.size()) + " FX", chip, juce::Justification::centred);
}

void PresetBrowserPanel::paint (juce::Graphics& g)
{
    // cards behind the two lists; the window chassis shows through everywhere else
    drawSegmentTrack (g, catTrack.toFloat());
    drawPanel (g, genreBox.getBounds().toFloat().expanded (4.f, 6.f));
    drawPanel (g, title.getBounds().getUnion (presetBox.getBounds()).toFloat().expanded (4.f, 6.f));
}

void PresetBrowserPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    auto top = r.removeFromTop (30);
    catTrack = top.removeFromLeft (330);
    auto cats = catTrack.reduced (3, 3);
    const int cw = cats.getWidth() / 3;
    catMain.setBounds (cats.removeFromLeft (cw));
    catAdlib.setBounds (cats.removeFromLeft (cw));
    catUser.setBounds (cats);
    folderBtn.setBounds (top.removeFromRight (110));
    top.removeFromRight (6);
    deleteBtn.setBounds (top.removeFromRight (80));
    top.removeFromRight (6);
    saveBtn.setBounds (top.removeFromRight (170));
    top.removeFromRight (6);
    newBtn.setBounds (top.removeFromRight (100));
    r.removeFromTop (8);
    auto bottom = r.removeFromBottom (22);
    description.setBounds (bottom);
    r.removeFromBottom (4);
    r.reduce (0, 6);
    auto left = r.removeFromLeft (160).reduced (4, 0);
    genreBox.setBounds (left);
    r.removeFromLeft (14);
    r.reduce (4, 0);
    title.setBounds (r.removeFromTop (24).withTrimmedLeft (14));
    presetBox.setBounds (r);
}

} // namespace vocalyst::ui
