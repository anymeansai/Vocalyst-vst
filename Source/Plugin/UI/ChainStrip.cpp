#include "ChainStrip.h"

namespace vocalyst::ui
{

class ChainStrip::Tile : public juce::Component, public juce::SettableTooltipClient
{
public:
    Tile (ChainStrip& o, VocalystProcessor& p, ModuleId mid) : owner (o), processor (p), id (mid)
    {
        auto& spec = moduleSpec (id);
        power.setClickingTogglesState (true);
        addAndMakeVisible (power);
        if (auto* param = processor.apvts.getParameter (enableId (id)))
            powerAtt = std::make_unique<juce::ButtonParameterAttachment> (*param, power);
        power.onStateChange = [this] { repaint(); };
        remove.setButtonText (juce::String::fromUTF8 ("\xc3\x97"));
        remove.getProperties().set ("ghost", true);
        remove.onClick = [this] { processor.removeModule (id); };
        addAndMakeVisible (remove);
        setTooltip (spec.description);
        setInterceptsMouseClicks (true, true);
    }

    ModuleId moduleId() const { return id; }
    void setSelected (bool s) { sel = s; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        auto& spec = moduleSpec (id);
        auto r = getLocalBounds().toFloat().reduced (2.f);
        const auto cat = categoryAccent (spec.category);
        const bool on = power.getToggleState();
        const float rad = t.tileRadius;
        juce::Path shape; shape.addRoundedRectangle (r, rad);
        if (t.metal)
        {
            juce::DropShadow (juce::Colours::black.withAlpha (0.30f), 6, { 0, 3 }).drawForPath (g, shape);
            g.setGradientFill (juce::ColourGradient (sel ? juce::Colour (0xfff2f3f5) : juce::Colour (0xffe6e8eb), 0.f, r.getY(),
                                                     sel ? juce::Colour (0xffd6d9dd) : juce::Colour (0xffc9cdd2), 0.f, r.getBottom(), false));
            g.fillPath (shape);
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (shape);
                g.setColour (juce::Colours::white.withAlpha (0.8f));  g.fillRect (r.getX() + rad, r.getY() + 1.f, r.getWidth() - 2.f * rad, 1.f);
                g.setColour (juce::Colours::black.withAlpha (0.2f));  g.fillRect (r.getX() + rad, r.getBottom() - 2.5f, r.getWidth() - 2.f * rad, 1.f);
            }
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.strokePath (shape, juce::PathStrokeType (1.f));
        }
        else
        {
            if (t.light) juce::DropShadow (juce::Colour (0x16121214), 8, { 0, 3 }).drawForPath (g, shape);
            else         juce::DropShadow (juce::Colours::black.withAlpha (0.45f), 10, { 0, 4 }).drawForPath (g, shape);
            if (sel && ! t.light) juce::DropShadow (juce::Colour (0x597d7dff), 12, { 0, 0 }).drawForPath (g, shape);
            g.setColour (sel ? t.accentSoft : t.tile);
            g.fillPath (shape);
            if (! sel) { g.setColour (dragged ? t.accent2 : t.border); g.strokePath (shape, juce::PathStrokeType (1.f)); }
        }
        if (sel)
        {
            g.setColour (t.accent2.withAlpha (t.light ? 0.22f : 0.30f));
            g.drawRoundedRectangle (r.expanded (2.f), rad + 2.f, 3.f);
            g.setColour (t.accent2);
            g.drawRoundedRectangle (r.reduced (0.5f), rad, 2.f);
        }
        else if (dragged && t.metal) { g.setColour (t.accent2); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.5f); }
        // category stripe
        g.setColour (on ? cat : cat.withAlpha (0.3f));
        g.fillRoundedRectangle (r.getX() + 10.f, r.getBottom() - 9.f, r.getWidth() - 20.f, 3.f, 1.5f);
        // name (engraved on metal)
        auto nameArea = getLocalBounds().reduced (8, 0).withTrimmedTop (26).withTrimmedBottom (15);
        const juce::String name (spec.name);
        g.setFont (font (14.5f, true));
        if (t.metal) { g.setColour (juce::Colours::white.withAlpha (0.45f)); g.drawFittedText (name, nameArea.translated (0, 1), juce::Justification::centred, 2); }
        g.setColour (on ? t.text : t.dim);
        g.drawFittedText (name, nameArea, juce::Justification::centred, 2);
        // drag handle dots
        g.setColour (t.dim.withAlpha (0.5f));
        for (int i = 0; i < 3; ++i) g.fillEllipse ((float) getWidth() * 0.5f - 7.f + (float) i * 6.f, 10.f, 3.f, 3.f);
    }

    void resized() override
    {
        power.setBounds (6, 5, 18, 18);
        remove.setBounds (getWidth() - 24, 4, 20, 20);
    }

    void mouseDown (const juce::MouseEvent&) override { owner.setSelected (id); if (owner.onSelect) owner.onSelect (id); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragged && e.getDistanceFromDragStart() > 6) { dragged = true; owner.tileDragStart (this); }
        if (dragged) owner.tileDragged (this, e.getEventRelativeTo (getParentComponent()).x);
    }
    void mouseUp (const juce::MouseEvent&) override { if (dragged) { dragged = false; owner.tileDragEnd (this); } }

    bool dragged = false;
private:
    ChainStrip& owner;
    VocalystProcessor& processor;
    ModuleId id;
    juce::ToggleButton power;
    juce::TextButton remove;
    std::unique_ptr<juce::ButtonParameterAttachment> powerAtt;
    bool sel = false;
};

//==============================================================================
ChainStrip::ChainStrip (VocalystProcessor& p) : processor (p)
{
    viewport.setViewedComponent (&container, false);
    viewport.setScrollBarsShown (false, true, false, true);
    addAndMakeVisible (viewport);
    addBtn.getProperties().set ("primary", true);
    addBtn.onClick = [this] { showAddMenu(); };
    container.addAndMakeVisible (addBtn);
    processor.addVocalystListener (this);
    rebuild();
}

ChainStrip::~ChainStrip() { cancelPendingUpdate(); processor.removeVocalystListener (this); }

void ChainStrip::chainChanged()
{
    if (dragging == nullptr) triggerAsyncUpdate();
}

void ChainStrip::handleAsyncUpdate()
{
    if (dragging == nullptr) rebuild();
}

void ChainStrip::setSelected (ModuleId id)
{
    selected = id;
    for (auto& t : tiles) t->setSelected (t->moduleId() == id);
}

void ChainStrip::rebuild()
{
    tiles.clear();
    auto order = processor.getChainOrder();
    for (auto id : order)
    {
        auto t = std::make_unique<Tile> (*this, processor, id);
        container.addAndMakeVisible (*t);
        tiles.push_back (std::move (t));
    }
    if (std::find (order.begin(), order.end(), selected) == order.end())
    {
        selected = order.empty() ? ModuleId::Count : order.front();
        if (onSelect) onSelect (selected);
    }
    setSelected (selected);
    layoutTiles (false);
}

void ChainStrip::layoutTiles (bool keepDragged)
{
    const int n = (int) tiles.size();
    const int totalW = n * (tileW + gap) + 90;
    container.setSize (juce::jmax (totalW, viewport.getWidth()), tileH);
    for (int i = 0; i < n; ++i)
    {
        auto* t = tiles[(size_t) i].get();
        if (keepDragged && t == dragging) continue;
        t->setBounds (i * (tileW + gap), 0, tileW, tileH);
    }
    addBtn.setBounds (n * (tileW + gap), (tileH - 34) / 2, 80, 34);
}

void ChainStrip::tileDragStart (Tile* t)
{
    dragging = t;
    dragIndex = -1;
    for (int i = 0; i < (int) tiles.size(); ++i) if (tiles[(size_t) i].get() == t) dragIndex = i;
    t->toFront (false);
}

void ChainStrip::tileDragged (Tile* t, int x)
{
    if (dragging != t || dragIndex < 0) return;
    t->setTopLeftPosition (juce::jlimit (0, container.getWidth() - tileW, x - tileW / 2), 0);
    const int target = juce::jlimit (0, (int) tiles.size() - 1, (x) / (tileW + gap));
    if (target != dragIndex)
    {
        auto moved = std::move (tiles[(size_t) dragIndex]);
        tiles.erase (tiles.begin() + dragIndex);
        tiles.insert (tiles.begin() + target, std::move (moved));
        dragIndex = target;
        layoutTiles (true);
    }
}

void ChainStrip::tileDragEnd (Tile* t)
{
    if (dragging != t) return;
    dragging = nullptr;
    std::vector<ModuleId> order;
    for (auto& tile : tiles) order.push_back (tile->moduleId());
    processor.setChainOrder (order);   // triggers chainChanged -> rebuild
}

void ChainStrip::showAddMenu()
{
    juce::PopupMenu menu;
    for (int c = 0; c < (int) ModuleCategory::NumCategories; ++c)
    {
        juce::PopupMenu sub;
        bool any = false;
        for (auto& m : allModules())
        {
            if ((int) m.category != c) continue;
            const bool inChain = processor.isInChain (m.id);
            sub.addItem ((int) m.id + 1, juce::String (m.name) + "  -  " + m.description, ! inChain, inChain);
            any = true;
        }
        if (any) menu.addSubMenu (categoryName ((ModuleCategory) c), sub);
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (addBtn), [this] (int r)
    {
        if (r <= 0) return;
        const auto id = (ModuleId) (r - 1);
        // insert before a trailing limiter so it stays last
        int index = -1;
        auto order = processor.getChainOrder();
        if (! order.empty() && order.back() == ModuleId::Limiter && id != ModuleId::Limiter) index = (int) order.size() - 1;
        processor.addModule (id, index);
        setSelected (id);
        if (onSelect) onSelect (id);
    });
}

void ChainStrip::paint (juce::Graphics& g)
{
    // the MIX page draws the card behind this strip
    drawSectionLabel (g, "Signal chain  -  drag tiles to re-order, click to edit", juce::Rectangle<int> (28, 7, 500, 14));
}

void ChainStrip::resized()
{
    viewport.setBounds (getLocalBounds().reduced (20, 0).withTrimmedTop (24).withTrimmedBottom (18));
    layoutTiles (false);
}

} // namespace vocalyst::ui
