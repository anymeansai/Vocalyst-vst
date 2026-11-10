# Vocalyst — Final Design Specification

Status: FINAL for implementation. Direction: **EDITORIAL MINIMAL** (winner), with the
depth/material grafts the judges asked for from *Modern Studio Glass* and *Graphite Console*.

Hero frame to verify against: `vocalyst_meters.png` (Mix > ADVANCED with METERS on, 1160 x 680).
Reference mock of the direction: `scratchpad/editorial/editorial_minimal_mix.png`
(note: the mock mislabels Gate as DYNAMICS; Gate is `ModuleCategory::Clean` — always read
category name/colour from `ModuleRegistry`, never hand-type it).

The old look (flat `#0b0b10`, violet `#8b5cf6` + cyan `#22d3ee`, flat grey panels, pill buttons,
plain knob arcs, rainbow category fills, green power buttons) is **retired in full**. Nothing
below reuses any of it.

---

## 0. The idea in one paragraph

Vocalyst becomes a monochrome, typographically driven instrument in the spirit of Teenage
Engineering / Ableton Live 12 / FabFilter. A four-step cool-neutral tonal stack
(ink -> surface -> raised -> overlay) replaces flat black; every edge is a crisp 1 px hairline;
data areas are **recessed wells** cut into **surface cards** that float on an ink background lit
by a faint light pool. The only chromatic colour is one **signal orange `#FF7A1F`** with a strict
budget: one primary button per screen, the active-tab underline, knob value arcs, the 2 px
"lamp bar" under any toggled control, the selected-row bar, and meter clip. The 29 module
category colours become six **muted inks** that appear only as a 2 px tick plus a three-letter
code — never as a fill or an arc. Knobs are physical objects: a recessed groove, a thick orange
arc, a machined cap with a cast shadow and a 10 o'clock highlight, a square-ended pointer, and a
**two-tone numeral readout** (big value, small unit). No glow anywhere.

---

## 1. Colour tokens

All tokens live in `namespace vocalyst::ui::colours` (`Source/Plugin/UI/VocalystLookAndFeel.h`).
Add the new functions; keep the old names as **aliases** so every caller compiles on day one,
then migrate callers file by file.

### 1.1 New tokens

| Token (C++) | Hex | Use |
|---|---|---|
| `colours::bg()` | `#101214` | Window background (ink). `VocalystEditor::paint` / `AutoKeyEditor::paint` paint a vertical gradient `#121518` (top) -> `#101214` (bottom) plus the light pool (3.4). Also the text colour on accent fills via `accentInk()`. |
| `colours::surface()` | `#16191D` | Header bar, footer bar, every card (ModulePanel, MacroPanel, MeterStrip, Tune cards, preset list card, Community card, Analyze card), chain tiles at rest, popup/combos' raised buttons base. |
| `colours::raised()` | `#1D2126` | Selected tile, selected list row, selected segmented cell, hairline-button hover fill, PillButton active fill, value label background while editing, genre selected pill. |
| `colours::overlay()` | `#23282E` | Pressed state of buttons, popup menu background, tooltip and AlertWindow background. |
| `colours::well()` | `#0C0E10` | Recessed data areas (3.3): spectrum, width-bar tracks, list viewports, value readouts, meter troughs, segmented-control track, preset display window, keyboard tray, AutoKey key display. Painted at alpha 0.7 over a card, 1.0 over bg. |
| `colours::hairline()` | `#2A3038` | Every 1 px rule and outline: cards, tiles, buttons, combos, knob groove lip, meter tracks, list separators, `+ ADD` dashed outline. |
| `colours::hairlineHi()` | `#3E4650` | Hover outline for buttons/combos/tiles, outline of the active segmented group, popup outline, spectrum input top edge, scrollbar thumb. |
| `colours::seam()` | `#000000` @ 0.55 | The dark half of a "seam groove" (3.5) and the inner-top shadow line of wells. |
| `colours::seamLight()` | `#FFFFFF` @ 0.05 | The light half of a seam groove, card inner-top highlight, inner-light on raised buttons. (Rendered at 1x this must stay visible; if an xvfb capture shows nothing, raise to 0.07 — never above 0.08.) |
| `colours::capTop()` | `#262B32` | Knob cap: highlight end of the radial gradient (10 o'clock). |
| `colours::capBottom()` | `#171B20` | Knob cap: edge end of the radial gradient. |
| `colours::capEdge()` | `#343B44` | Knob cap: 1 px rim base colour (rim is a vertical gradient, 4.4). |
| `colours::text()` | `#F2F4F6` | Primary text, wordmark, knob pointer, values, active tab, selected-tile outline, power toggle ON fill, output spectrum line, peak-hold ticks, meter segments above -6 dB. |
| `colours::text2()` | `#A3ABB5` | Secondary: descriptions, inactive tabs, hairline-button labels, knob titles, value units, meter segments below -6 dB, spectrum legend, combo text at rest. 7.4:1 on surface. |
| `colours::text3()` | `#5F6873` | Tertiary: structural eyebrows (SIGNAL CHAIN, KEY, PRESET, latency), tile index numerals, category codes, axis labels, hints, sung-pitch line, disabled glyphs. ~3.2:1 — **only for eyebrows >= 9.5 px Medium, hints and axis numbers; never for values or names.** |
| `colours::accent()` | `#FF7A1F` | THE accent (budget in 1.3). |
| `colours::accentHover()` | `#FF8A3A` | Primary button hover. |
| `colours::accentDown()` | `#E86E1A` | Primary button pressed. |
| `colours::accentInk()` | `#101214` | Text / glyph on an accent fill. |
| `colours::danger()` | `#E5484D` | Destructive hover only: REMOVE / DELETE / tile-x text and a 60 %-alpha outline on hover. Never a fill, never at rest. |

### 1.2 Aliases (keep so nothing breaks; migrate, then delete)

```cpp
inline juce::Colour panel()      { return surface(); }
inline juce::Colour panelLight() { return raised(); }
inline juce::Colour outline()    { return hairline(); }
inline juce::Colour textDim()    { return text2(); }
inline juce::Colour accent2()    { return accent(); }   // cyan is gone; callers must stop using it
inline juce::Colour ok()         { return accent(); }   // green is gone; only "Sent" status text may use it
```

### 1.3 Accent budget (enforced by review, not by code)

Orange appears **only** as:
1. The one primary button per screen: ANALYZE (header), APPLY SUGGESTIONS (Analyze overlay), NEW CHAIN (presets), SEND TO VOCALYST (AutoKey).
2. The 2 px active-tab underline.
3. Knob value arcs (all knobs, every page — never a category colour).
4. The 2 px lamp bar under any toggled control (4.7).
5. The 2 px selected bar on list/genre rows and the drag insertion marker.
6. Meter clip segment, confidence bar, corrected pitch line, the winning chroma class, the AUTO KEY "linked" dot, the focus ring, the right leg of the logo.

Never as a background, a glow, a tile fill, a category colour, a popup highlight, or text larger than a button label (except the AUTO KEY dot/`BYPASS` label).

### 1.4 Category inks — `Source/Core/ModuleRegistry.cpp`, `categoryColour()`

Change only the six hex values (callers are UI-only: ChainStrip, ModulePanel, MacroPanel, TuneView; AnalyzePanel uses `ok()` today and must switch to the accent tick, 5.11).

| Category | Code | Old | **New** |
|---|---|---|---|
| Clean | CLN | `#22d3ee` | `#7FB5C9` |
| Dynamics | DYN | `#f59e0b` | `#C9A86B` |
| Tone | TON | `#4ade80` | `#8FBF9A` |
| Color | COL | `#f43f5e` | `#C98A7F` |
| Modulation | MOD | `#a78bfa` | `#A89BC9` |
| Space | SPC | `#60a5fa` | `#7F9BC9` |

Add `inline const char* categoryCode (ModuleCategory)` next to `categoryName()` returning the three-letter code (or derive it in the UI as `categoryName().substring(0,3).toUpperCase()` — but note "Color" -> "COL", "Modulation" -> "MOD", "Space" -> "SPA" vs. spec "SPC": prefer the explicit function).

Category inks are used **only** for: the 12 x 2 px tick on a chain tile, the category eyebrow in the ModulePanel header, the tick on MacroPanel "active chain" chips, the tick before an Analyze suggestion. Never as a knob arc, button fill, tile background or chip fill.

---

## 2. Typography

Embedded Inter only (Regular / Medium / SemiBold / Bold via BinaryData). Construct with
`juce::FontOptions`; measure with `juce::GlyphArrangement::getStringWidth`. Tracking via
`Font::withExtraKerningFactor` (proportional to height: `0.12f` == +0.12 em).

### 2.1 Helpers (add to `VocalystLookAndFeel.h`, keep the existing four)

```cpp
inline juce::Font font (float h, bool semibold = false);        // existing: Regular / SemiBold
inline juce::Font fontMedium (float h);                         // existing
inline juce::Font fontBold (float h);                           // existing
inline juce::Font fontLabel (float h)   { return fontMedium (h).withExtraKerningFactor (0.12f); }  // was 0.08 — eyebrows
inline juce::Font fontEyebrow (float h) { return fontLabel (h); }                                  // alias, reads better at call sites
inline juce::Font fontButton (float h)  { return font (h, true).withExtraKerningFactor (0.08f); }
inline juce::Font fontTab (float h)     { return font (h, true).withExtraKerningFactor (0.12f); }
inline juce::Font fontValue (float h)   { return font (h, true).withExtraKerningFactor (-0.01f); }
inline juce::Font fontTitle (float h)   { return font (h, true).withExtraKerningFactor (-0.015f); }
inline juce::Font fontWordmark (float h){ return fontBold (h).withExtraKerningFactor (0.20f); }
```

### 2.2 Roles

| Role | Helper | Size | Colour | Notes |
|---|---|---|---|---|
| Wordmark `VOCALYST` | `fontWordmark` | 13 | `text` | Uppercase. AutoKey: 12 Bold +0.20 em as a title eyebrow. |
| Structural eyebrow (SIGNAL CHAIN, KEY, PRESET, INPUT, OUTPUT, MIX, latency, stat labels, tile index, category code, `13 MODULES`) | `fontEyebrow` | 9.5 | `text3` | Uppercase. Control-related eyebrows (e.g. `ADVANCED`, knob title) use 10 / `text2`. |
| Tabs | `fontTab` | 11 | inactive `text2`, hover/active `text` | Uppercase. |
| Button label | `fontButton` | 11 | see 4.6 | Uppercase; `getTextButtonFont` returns this. |
| Segmented cell | `fontButton` | 10.5 | selected `text`, else `text2` | +0.10 em (use `fontTab(10.5)` minus a touch: `font(10.5,true).withExtraKerningFactor(0.10f)`). |
| Knob title | `fontEyebrow` | 10.5 | `text2` | Uppercase, centred. |
| Knob value | `fontValue` | 16 | `text` (dragging: `accent`) | Unit suffix `fontMedium(11)` `text2`, baseline aligned (4.10). Macro value 20. Footer small-knob value `fontMedium(12)`. |
| Module title | `fontTitle` | 20 | `text` | |
| Module description | `font` | 12 | `text2` | |
| Category eyebrow above title | `fontEyebrow` | 10 | category ink + `text3` | `DYNAMICS  ·  01 / 13` — ink for the name, `text3` for the position. |
| Header preset name | `fontValue` | 14 | `text` | `Pop — Dry Intimate` (em dash; replace " - " when building the string). |
| Header preset meta | `fontEyebrow` | 9.5 | `text3` | `POP · MAIN VOCAL · 07 / 99` (middle dots, zero-padded). |
| Mode row | `fontEyebrow(10)` `text` + `font(11)` `text3` | | | `ADVANCED` + `Full control of every effect`. |
| Combo text | `fontMedium` | 12.5 | `text` | Popup rows `font(13)`, row height 26; section headers eyebrow 9.5 `text3`. |
| List row name / description | `fontMedium(13)` / `font(11.5)` | | `text` / `text2` | FX count: eyebrow 9.5 `text3` `13 FX`. Genre rows `fontMedium(12.5)`. |
| Hints, legends, footer hint | `font` | 11 | `text3` | |
| Axis / scale labels | `font` | 9.5 | `text3` | Spectrum, pitch graph, width bands, chroma. |
| Analyze overlay | title `fontTitle(20)`; intro `font(12)` `text2`; stat value `fontValue(22)` (-0.02 em); stat label eyebrow 9.5; suggestion name `fontMedium(13)`; body `font(12)` `text2` | | | |
| AutoKey key display | `fontTitle(44)` (-0.02 em) | | `text` | Confidence line `font(12)` `text2`; chroma labels 9.5 `text3`. |
| Tooltip | `font` | 11.5 | `text` on `overlay` | |

Rules: all uppercase text gets positive tracking; never two weights on one line except
value+unit, name+meta and eyebrow+position pairs; digits below 11 px appear only in eyebrows
and axis labels; single-line labels are centred in boxes that are multiples of 8 px; two-line
copy uses 1.35x line height.

---

## 3. Spacing, radius, stroke, depth

### 3.1 Grid
* 8 px grid everywhere; 16 px outer gutters; 24 px card padding; 8 px between siblings; 12 px between cards is replaced by 8 (strict grid).
* Window **1160 x 680** (unchanged). Vertical budget: header 0–56, MixView 56–616, footer 616–680.
* MixView interior = `getLocalBounds().reduced (16, 8)`: mode row 64–88 (24 high), gap 8, chain strip 96–208 (112 high), gap 8, module card 216–608; with METERS on: module card 216–440, gap 8, meter card 448–608 (160 high).

### 3.2 Radii
| Element | Radius |
|---|---|
| Buttons, combos, segmented container, value readout well, tile `+ ADD` | 3 |
| Chain tiles, popup menu, list-row selected fill, small wells (meter trough) | 4 |
| Cards, keyboard tray, preset display window, large wells | 6 |
| Analyze card | 8 |
| Logo tile (AutoKey header) | 6 |

### 3.3 Strokes
* Hairlines: 1 px, drawn with `drawRoundedRectangle (r.reduced (0.5f), radius, 1.f)` or `fillRect` on integer coordinates for straight rules. No 0.5/1.5 px outlines anywhere except glyphs.
* Glyph strokes: 1.5 px, butt/square caps (1.2 px for combo chevrons).
* Knob arc: 3 px (module), 3.5 px (macro), 2 px (footer). Pointer 2 / 2.5 / 1.5 px, square ends.
* Lamp bar / tab underline / selected bar: 2 px, square ends.

### 3.4 Depth system (three material levels + one light)
1. **bg plane** (ink + light pool): bare eyebrows, the chain strip (no box; the tiles are the objects), the mode row.
2. **surface plane**: header, footer, cards (3.6), tiles.
3. **raised** / **overlay**: selection, hover, popups.
4. **wells** cut into cards for data (3.7).

Light pool (`VocalystEditor::paint`, `AutoKeyEditor::paint`): after the bg gradient, a radial
`ColourGradient` white @ 0.04 at `(w*0.5, 0)` to transparent at radius 520, `fillAll`. This is
the only "lighting" on the page; it must be visible in the xvfb capture (compare top-centre vs.
bottom corners; if the difference is < 2/255, raise to 0.05).

### 3.5 Seam groove (graft from Graphite Console)
Two adjacent 1 px lines: `seam()` then `seamLight()` one pixel below (or above for a top edge).
Helper `ui::drawSeamH (g, x1, x2, y)` draws seam at `y`, light at `y+1`. Use it for: the header's
bottom edge (seam y 55, light y 56 is painted by the editor bg — so header draws seam at 55 and
light is skipped; instead MixView paints `seamLight` at its own y 0), the footer's top edge
(seam y 0 of footer, light y 1), the ModulePanel rule under the description, the rule under the
MeterStrip header, and the divider between Analyze stats and suggestions. Nowhere else.

### 3.6 Card recipe — `ui::drawCard (juce::Graphics&, juce::Rectangle<float>, float radius, const juce::Image* shadow)`
1. Shadow: black @ 0.35, blur radius 24, offset (0, 8). **Never computed per paint**: `ui::CardShadow` holds a `juce::Image` rebuilt in `resized()` (`juce::DropShadow (c, 24, {0,8}).drawForPath` into an image `bounds.expanded (32)`), drawn with `g.drawImageAt`. The parent (`MixView`, `TuneView`, `PresetBrowserPanel`) owns the shadows for its card children and draws them in its own `paint()` so a 30 Hz MeterStrip repaint never re-blurs anything.
2. Fill `surface()` with `fillRoundedRectangle`.
3. Outline `hairline()` 1 px at `reduced (0.5f)`.
4. Inner top highlight: `seamLight()` (white @ 0.05) as a 1 px line from `x + radius` to `right - radius` at `y + 1`.
Cards are not opaque (`setOpaque(false)`, the JUCE default); the bg gradient shows through nothing because the fill is solid — the gradient matters only *around* cards.

### 3.7 Well recipe — `ui::drawWell (juce::Graphics&, juce::Rectangle<float>, float radius)`
1. Fill `well()` at alpha 0.7 (over a card) — pass `alpha` as a parameter, default 0.7; 1.0 when on bg.
2. 1 px `seam()` line along the inside top edge (inner shadow).
3. 1 px `hairline()` outline at `reduced (0.5f)`, alpha 0.6.
No highlight, no outer shadow.

### 3.8 Raised button face — `ui::drawRaised (g, rect, radius, bool hover, bool down)`
Fill `raised()` (`overlay()` when down), outline `hairlineHi()` on hover else `hairline()`,
inner top highlight `seamLight()` unless down (down gets a 1 px `seam()` inner top line instead).
Used for the active segmented cell, PillButton active state and the selected genre pill.

---

## 4. Component drawing recipes

All in `Source/Plugin/UI/VocalystLookAndFeel.cpp` unless noted. Free helpers go in
`namespace vocalyst::ui` in the header so every panel shares one stroke language.

### 4.1 Rotary knob — `drawRotarySlider`
Derive everything from `D = min(w, h) - 8`, `R = D/2`, centre `c`, rotary params unchanged
(`pi*1.25 .. pi*2.75`, `stopAtEnd`). Angle math and the bipolar zero-angle logic stay exactly as today.
Three size classes:

**LARGE** (`D >= 56`: ModulePanel 72 px ring, MacroPanel 112 px ring, Tune correction knobs)
1. **Groove** (recessed track, graft from Glass): full 270° arc at radius `Rg = R - 2`, stroke 3 px, colour `well()` @ 0.9; then a 1 px `hairlineHi()` @ 0.5 arc at radius `Rg + 2` (the lit outer lip). Butt caps.
2. **Value arc**: 3 px (macro 3.5 px) `accent()` at radius `Rg`, from the zero angle to the value angle, **butt caps, no halo, no glow**. Bipolar: a 1 px `text3` tick outside the ring at the zero angle from `R + 1` to `R + 4`.
3. **Cap shadow**: ellipse radius `Rc = R - 8` (4.5 px of air past the groove), `juce::DropShadow (black @ 0.45, 6, {0, 2})`. Cache: `ui::KnobShadowCache::get (int diameter)` returns a `juce::Image` keyed by integer diameter (static `std::map`), drawn with `drawImageAt`. Rendered once per size at runtime — not an asset.
4. **Cap body**: ellipse `Rc`, **radial** `ColourGradient` centred at `(c.x - 0.35 Rc, c.y - 0.35 Rc)`: `capTop()` at 0 -> `capBottom()` at 1.0 (light from 10 o'clock). Then the rim: `drawEllipse` 1 px with a **vertical** gradient white @ 0.12 (top) -> black @ 0.35 (bottom) blended over `capEdge()` (implement as: stroke `capEdge()` 1 px, then stroke the same ellipse 1 px with the vertical white/black gradient).
5. **Bevel ring**: ellipse radius `Rc - 1.5`, 1 px white @ 0.06.
6. **Pointer**: 2 px (macro 2.5 px) line, square ends, colour `text()`, from radius `0.42 Rc` to `0.90 Rc` along the value angle. The pointer is the only mark on the cap.
7. **Macro ticks only** (ring >= 100): 11 one-pixel `text3` @ 0.5 ticks, 3 px long, outside the lip at radius `R + 2 .. R + 5` every 27°; the bipolar zero tick is 5 px and `text2`. No ticks on 72 px module knobs.

**MEDIUM** (`40 <= D < 56`, not used by current layouts but keep the branch): groove 2.5 px, arc 2.5 px, cap `R - 7`, no bevel ring, no ticks.

**SMALL** (`D < 40`: footer INPUT / MIX / OUTPUT 28 px ring): groove 2 px `well()`, arc 2 px, cap `Rc = R - 5.5` **flat** fill `raised()` + 1 px `capEdge()`, no shadow, no gradient, no bevel; pointer 1.5 px from `0.3 Rc` to `0.9 Rc`.

**States**: hover (`s.isMouseOverOrDragging()`) -> rim top white @ 0.18, lip `hairlineHi()` @ 0.8; dragging -> value text `accent()` (4.10). Disabled -> arc `text3` @ 0.6, cap flat `surface()` + `hairline()` edge, pointer `text3`, no shadow.
`Knob` must repaint on `mouseEnter/mouseExit` (add `setRepaintsOnMouseActivity(true)` on the slider) and set `MouseCursor::DraggingHandCursor`? — no: keep the default arrow; hand cursor is for tiles/rows only.

**Accent discipline**: the arc is always `accent()`. `Knob(title, param, accent)` keeps its signature; `ModulePanel.cpp:75`, `TuneView.cpp:162`, `MacroPanel.cpp` and FooterBar now pass `colours::accent()`. `rotarySliderFillColourId` remains honoured so the API still works, but no caller passes a category colour.

### 4.2 Knob component — `Knob::resized`
* Standard cell 128 x 120 (ModulePanel `reduced(4,2)` -> 120 x 116): title 14 px row (eyebrow 10.5 `text2`, centred) -> gap 6 -> slider (ring area, 72 px) -> value row 20 px (TextBoxBelow 84 x 20).
  `slider.setTextBoxStyle (TextBoxBelow, false, 84, 20)`.
* Macro cell 160 x 184: caption eyebrow 10.5 `text2` (14 px) -> ring 112 -> value 24 (SemiBold 20) -> description `font(11)` `text3` (16 px).
* Footer small knob: 28 x 28 ring, **value to its right** (46 px wide, `fontMedium(12)` `text`), no title (the group eyebrow sits above). Implement as `setTextBoxStyle (TextBoxRight, false, 46, 20)` inside FooterBar's three knobs (they are plain `Knob`s today; add `Knob::setCompact(bool)` which hides `title` and switches the text box to the right — additive API).

### 4.3 Value readout — `createSliderTextBox`
Return a `ui::ValueLabel : juce::Label` (new class, header):
* `paint()`: well recipe (3.7) at alpha 0.6, radius 3, then split `getText()` at the **last space**: value in `fontValue(16)` `text()` (or `accent()` while the parent slider is being dragged — check `dynamic_cast<juce::Slider*>(getParentComponent())->isMouseButtonDown()`), unit in `fontMedium(11)` `text2()`, baseline-aligned, the pair centred as a group (measure both with `GlyphArrangement::getStringWidth`, 3 px between). If there is no space (e.g. `12`), draw the whole string as the value.
* Hover (`isMouseOver` on the Knob or label): well alpha 0.9. Editing: `backgroundWhenEditingColourId = raised()`, `outlineWhenEditingColourId = accent()`, caret `text()`; the editor shows the full string; numeric parsing is unchanged.
* Macro knobs: `fontValue(20)` / unit 12. Footer compact: `fontMedium(12)` only, no split, no well (bare text).

### 4.4 Buttons — `drawButtonBackground` / `drawButtonText`
Shape: rectangle, **radius 3**, height 28 (24 inside segmented groups, 28 icon buttons), horizontal padding 12, label `fontButton(11)` uppercase, `drawFittedText (reduced (6, 0))`. Variant is chosen from (in order): `Component::getProperties()["tab"]`, `["segment"]`, `["primary"]`, `["destructive"]`, `["icon"]`, then `PillButton::isActive()` / `getToggleState()`.

| Variant | Rest | Hover | Down | Active / On | Disabled |
|---|---|---|---|---|---|
| **Hairline** (default: SAVE AS USER PRESET, OPEN FOLDER, LISTEN AGAIN, CLOSE, RESET, MATCH, METERS, BYPASS, FOLLOW MIDI NOTES, AUTO KEY, SIMPLE/ADVANCED when not segmented) | transparent fill, 1 px `hairline()`, label `text2` | `raised()` fill, `hairlineHi()`, label `text` | `overlay()` fill | `raised()` fill, `hairlineHi()`, label `text`, **+ lamp bar (4.7)** | label @ 0.4, no hover |
| **Primary** (`properties["primary"] = true`: ANALYZE, APPLY SUGGESTIONS, NEW CHAIN, SEND TO VOCALYST) | `accent()` fill, no outline, label `accentInk()` | `accentHover()` | `accentDown()` | — | fill @ 0.4 |
| **Destructive** (`["destructive"]`: REMOVE FROM CHAIN, DELETE, tile x) | hairline | label `danger()`, outline `danger()` @ 0.6 | `overlay()` | — | |
| **Warning toggle** (BYPASS when engaged) | hairline + label `accent()` + outline `accent()` @ 0.6 + lamp bar | | | | |
| **Segmented** (`["segment"] = "left"/"mid"/"right"`; groups: SIMPLE/ADVANCED, NATURAL/TIGHT/HARD, MAIN VOCAL/AD-LIBS/USER) | **owner** paints one well (3.7, alpha 0.6, radius 3, hairline) around the union of the cells expanded 2 px; inactive cell: no fill, label `text2` | cell outline `hairlineHi()`, label `text` | | active cell: raised face (3.8) + lamp bar + label `text` | |
| **Tab** (`["tab"] = true`: PRESETS/MIX/TUNE/COMMUNITY) | no background ever; `fontTab(11)` `text2` | `text` | | `text` + 2 px `accent()` underline exactly the glyph-run width, flush to the header bottom (y 54–56) | |
| **Icon** (`["icon"] = "chevL"/"chevR"/"x"/"plus"/"folder"`: prev/next, tile x, OPEN FOLDER glyph) | 28 x 28 hairline (tile x: no outline), glyph 1.5 px `text2` | glyph `text`, outline `hairlineHi()` (tile x: `danger()`) | | | |

`drawButtonText` draws the glyph instead of the text when `["icon"]` is set, so `prevBtn`/`nextBtn`/`remove` keep their `"<"`, `">"`, `"x"` texts and existing tests that read button text still pass. Mark primaries by setting `properties["primary"]`; remove the old `buttonColourId = accent2().withAlpha(0.25)` (HeaderBar.cpp:50) and `ok().withAlpha(0.35)` (HeaderBar.cpp:85) calls.

### 4.5 PillButton (header, owned file)
Keep `setActive/isActive`. Add `enum class Style { Standalone, Segment, Tab }` + `setStyle (Style)` which sets the matching Component property, so callers write `tabMix.setStyle (PillButton::Style::Tab)`. Default `Standalone` keeps every other caller unchanged.

### 4.6 Button label colours
Hairline `text2` -> hover/active `text`; primary `accentInk()`; destructive hover `danger()`; BYPASS engaged `accent()`; disabled 40 % alpha; tabs per 4.4.

### 4.7 Lamp bar (graft from Graphite Console) — `ui::drawLampBar (g, buttonRect)`
A 2 px `accent()` bar from `x + 8` to `right - 8` at `y = height - 4`, square ends, **no glow**. Drawn under every toggled control: METERS on, MATCH on, AUTO SEND on, FOLLOW MIDI NOTES on, the active segmented cell, BYPASS engaged (with the accent label). It is the same visual as the tab underline, so "on" reads identically everywhere.

### 4.8 Power toggle — `drawToggleButton`
Circle: 14 px (tiles), 16 px (ModulePanel header), 18 px (Tune CORRECTION). Glyph = arc 35°–325° plus a vertical stem from the top to the centre, 1.5 px, butt caps, inside `reduced (s * 0.28)`.
* ON: fill `text()` `#F2F4F6`, glyph `accentInk()`.
* OFF: 1 px `text3` outline, glyph `text3`. Hover: outline and glyph `text2`.
* Disabled: 40 % alpha.
No green, no orange, no halo. (The accent budget excludes power toggles on purpose: 13 orange dots in the chain would blow it.)

### 4.9 Combo box — `drawComboBox` / `positionComboBoxText`
Height 28. **Recessed** (opposite polarity to buttons, graft from Console): well recipe (3.7) alpha 0.6, radius 3; text `fontMedium(12.5)` `text` with 10 px left pad (`label.setBounds (10, 1, w - 34, h - 2)`); chevron-down 8 x 5, 1.2 px, `text3`, right inset 10. Hover: outline `hairlineHi()`; open/focused (`box.isPopupActive()` or `hasKeyboardFocus`): outline `text()`; disabled: text `text3`.
Set `ComboBox::backgroundColourId = transparentBlack` so the LnF owns the fill.

### 4.10 Popup menu — `drawPopupMenuBackground` + `drawPopupMenuItem` override
Background `overlay()`, 1 px `hairlineHi()` outline, radius 4, `DropShadow (black @ 0.5, 16, {0, 6})` (JUCE draws popups in their own window; the shadow via `getPopupMenuBorderSize` + `drawPopupMenuBackground` is acceptable here since popups are not animated). Rows 26 high, `font(13)` `text`; highlighted row `raised()` fill + `text` label (**no accent fill**); ticked items get a 9 px check polyline in `accent()`; separators 1 px `hairline()`; section headers eyebrow 9.5 `text3`; sub-menu arrows 1.2 px chevrons `text3`; disabled items `text3` @ 0.6.
Set `PopupMenu::highlightedBackgroundColourId = raised()`, `highlightedTextColourId = text()`.

### 4.11 Scrollbar — `drawScrollbar`, `getDefaultScrollbarWidth = 6`
Thumb `hairlineHi()` radius 3, 1 px inset from the edges; hover `text3`; no track. Horizontal thumb under the chain row.

### 4.12 Level meter — `LevelMeter` (FooterBar.h, owned)
Two rows (L/R) inside a well (3.7, alpha 1.0, radius 4) 116 x 18 at the group position; each row = 28 segments 3 x 5 px with 1 px gaps (= 111 px), rows 2 px apart.
* Segment OFF: `hairline()`.
* ON below -6 dBFS: `text2()`; -6 .. 0: `text()`; the **last 2 segments** (>= -0.5 dB) are `accent()` and hold for 1 s on clip.
* Peak hold: one segment in `text()` held at the max, decays after 1 s (keep `peakL/peakR` + timestamps **inside `LevelMeter`**, updated in the existing 30 Hz `setLevels` path; FooterBar's API is unchanged).
* Mapping: -60 .. 0 dB linear across 28 segments. All `fillRect` on integer coordinates (no antialiasing).
* Idle (no audio): all segments OFF — the well and the dark segments must look designed on their own (tested by the xvfb capture of pages other than the hero).

### 4.13 Glyph set — free functions in `VocalystLookAndFeel.h`
All `juce::Path`, stroked 1.5 px (chevron-down 1.2 px), butt caps, sized to a 14/16/18 px box, colour `text3` at rest / `text2` on hover / `text` when the owner is active / `danger` on destructive hover:
`drawChevron (g, rect, dir, px)` (7 x 11 prev/next; 8 x 5 combo), `drawClose (g, rect)` (two diagonals 8 x 8), `drawPlus (g, rect)` (10 x 10), `drawPowerGlyph (g, rect)`, `drawFolder (g, rect)` (14 x 11 outline with a 5 px tab), `drawCheck (g, rect)` (9 px polyline), `drawDot (g, centre, d)` (filled circle: 4 px accent "linked" dot), `drawLogoMark (g, rect, accent)` (section 6). No drag-handle grip dots: the whole tile is the handle and the cursor becomes a hand.

---

## 5. Page by page

Coordinates are for 1160 x 680; everything else keeps today's bounds logic unless listed.

### 5.1 Editor background — `VocalystEditor::paint`
Gradient `#121518` -> `#101214` top to bottom, then the light pool (3.4). `resized`: header 56, footer 64 (was 64/72), pages in between. Analyze overlay still covers everything.

### 5.2 Header — `HeaderBar` (56 px)
Fill `surface()`; 1 px `seam()` at y 55 (MixView paints the `seamLight` line at its own y 0).
* **Logo**: mark 20 x 20 at (16, 18) (6.1); wordmark `fontWordmark(13)` at x 44, vertically centred; 1 px `hairline()` vertical rule 24 tall at x 152.
* **Preset display window** (graft from Console): one well (3.7, alpha 1.0, radius 4) 256 x 36 at (168, 10). Inside: `prevBtn` icon 28 x 28 at (172, 14); name column x 208..388: `presetName` `fontValue(14)` `text` at y 12 (18 high), `presetMeta` eyebrow 9.5 `text3` at y 32; `nextBtn` at (392, 14). The icon buttons inside the well draw **no outline** at rest (set `properties["icon"]` and `properties["bare"] = true`). Build the strings: name with an em dash, meta `POP · MAIN VOCAL · 07 / 99` (`String::formatted ("%02d / %02d")`).
* **Tabs**: text-only tab buttons (`Style::Tab`) starting x 448, 24 px gaps, widths from `GlyphArrangement::getStringWidth (fontTab(11), text) + 16`; vertically the hit rect is the full 56 px; the active underline is 2 px `accent()` at y 54–56 as wide as the glyph run. If the run collides with the right cluster at 1160, shrink the scale combo to 96 first, then the gaps to 20.
* **Right cluster**, right-aligned to x 1144, 8 px gaps: `analyzeBtn` primary 88 x 28; `autoKeyBtn` hairline 76 x 28 (text stays `AUTO KEY`; when `processor.isAutoKeyLinked()` set `properties["linked"] = true` and `drawButtonText` draws a 4 px `accent()` dot 6 px before the label — **remove the `"AUTO KEY *"` string swap**); 8 px extra air; `scaleBox` 104 x 28; `keyBox` 56 x 28; `keyLabel` eyebrow 9.5 `text3` right-aligned 8 px before it; a 1 px vertical rule 24 tall 12 px before the label. All at y 14.
* While analysing: ANALYZE becomes hairline with label `LISTENING…` and a 2 px accent progress line growing left to right along its bottom edge (reuse the lamp-bar painter with a width fraction).

### 5.3 Mode row — `MixView` (y 64–88 in editor space)
Left: `ADVANCED` eyebrow 10 `text` + `Full control of every effect` `font(11)` `text3` (SIMPLE: `SIMPLE` + `Six macro knobs that drive the whole chain`). Right: SIMPLE | ADVANCED as a 24-high segmented group, cells 88 wide (`modeSimple.setStyle (Segment)`, `modeAdvanced` likewise); MixView paints the well track behind them in `paint()` using their bounds from `resized()`.

### 5.4 Chain strip — `ChainStrip` (height `tileH + 32` = 112; constants become `tileW = 96, tileH = 80, gap = 8`)
No card. Row 1 (16 px): eyebrow `SIGNAL CHAIN` 9.5 `text3` at x 0 + `drag to re-order, click to edit` `font(10.5)` `text3` 8 px after; right-aligned eyebrow `13 MODULES` (count from `tiles.size()`). Viewport at y 16, height 80 + 8 for the 6 px horizontal scrollbar (no arrows; `viewport.setScrollBarsShown (false, true, false, false)`).

**Tile** (`ChainStrip::Tile::paint`, 96 x 80, radius 4):
* Rest: `surface()` fill, 1 px `hairline()`.
* Anatomy: power toggle 14 at (8, 8); index numeral `01` eyebrow 9.5 `text3` top-right inset 8 (y 8); module name `fontMedium(12.5)` `text` centred in y 32–48, up to 2 lines (`drawFittedText (..., 2)` with `minimumHorizontalScale 0.9`; fall back to 11.5 when the first line would be scaled); bottom-left at y 69: a 12 x 2 px tick in `categoryColour (spec.category)` + the category code eyebrow 9 `text3` 6 px after it.
* Hover: outline `hairlineHi()`; the index numeral is replaced by the remove `x` glyph (12 px, `text3` -> `text`; `remove` button bounds 20 x 20 at top-right, visible only on hover: `remove.setVisible (isMouseOver (true))` in `mouseEnter/mouseExit`). Cursor `PointingHandCursor`.
* Selected: `raised()` fill + 1 px `text()` outline. Nothing else changes.
* Power off: name `text3`, tick at 33 % alpha, toggle ring outline.
* Dragging: `DropShadow (black @ 0.5, 12, {0, 4})` drawn by the tile while `isDragging` (only one tile at a time; acceptable per paint), outline `text()`; ChainStrip paints a 2 x 80 `accent()` insertion marker between tiles at the computed target; after the drop the numerals renumber (they are derived from the index, so `repaint()` suffices). Reorder logic untouched.
* Disabled tile (no param): 40 % alpha.

**`+ ADD`** (`addBtn` 86 x 80 at the end of the row, same gap; `container` width = `n * (tileW + gap) + 86`): 1 px dashed `hairline()` outline (`PathStrokeType::createDashedStroke`, dashes `{4, 4}`), radius 4, `+` glyph 18 px light (`drawPlus` scaled, 1.5 px) centred at y 30, `ADD` eyebrow 9.5 at y 54; `text2` -> `text` on hover, outline `hairlineHi()`. Opens the same category sub-menu popup (styled by 4.10).

### 5.5 Module panel — `ModulePanel` (card, 3.6)
Card padding 24 (`getLocalBounds().reduced (24, 0)` horizontally; vertical positions below are card-relative):
* Category eyebrow at y 16: `categoryName(...).toUpperCase()` in `categoryColour (spec.category)` + `  ·  01 / 13` in `text3` (position = index in chain + 1 / chain size; ModulePanel needs `setChainPosition (int index, int count)` — additive — called by MixView when the selection changes).
* Title row at y 34 (20 high): `power` toggle 16 + 12 gap + `title` `fontTitle(20)`.
* `description` `font(12)` `text2` at y 58 (16 high).
* Seam groove (3.5) at y 84, inset 24.
* Right-aligned on the title row: `PRESET` eyebrow 9.5 `text3` + `presetBox` combo 160 x 28 + 8 + `removeBtn` 88 x 28 (`properties["destructive"]`, text `REMOVE`); the standalone `category` label is removed from the right (it moved to the eyebrow line). Keep the `category` Label member but position it as the eyebrow (set its font/colour accordingly) so no member is deleted.
* Knob grid from y 96: cells **128 x 120**, left-aligned (`perRow = max (1, width / 128)`, `cellW = 128` fixed — not spread), combos in the grid use the 28-high combo with an eyebrow above inside the same cell.
* **Empty-space rule** (judges' finding): when METERS is off the card would be 392 px high with one row of knobs. Add `int ModulePanel::preferredHeight() const` (= 96 + rows * 120 + 24) and let `MixView::resized` give the module card `min (remaining, preferredHeight())`; the leftover stays bare bg plane. With METERS on the card is 224 px and content fills it.

### 5.6 Macro panel — `MacroPanel` (card)
Six macro cells 160 x 184 centred as one row (total 960) at y 24; caption eyebrow 10.5 `text2` above, value SemiBold 20 below, description `font(11)` `text3` under it. Captions keep a 2 px x 12 px tick in the macro's category ink before the caption text (replaces coloured arcs). `ACTIVE CHAIN` eyebrow + chips along the card bottom (y = h - 52): chips 22 high, radius 3, `surface()` fill, 1 px `hairline()`, 12 x 2 tick in the module's ink + name `fontMedium(11)` `text2`; off modules at 40 % alpha. No coloured chip fills (`MacroPanel.cpp:71-73` change).

### 5.7 Meter strip — `MeterStrip` (card, 160 high)
Header row (16 px): eyebrow `SPECTRUM` + legend as two 10 x 2 px swatches (`hairlineHi` "input", `text` "output") with 9.5 `text3` labels; right: `IN -13.6 dB   OUT -19.8 dB` as eyebrow pairs, values `font(11)` `text2`. Seam groove under the header.
* Spectrum well (left, width minus imager): well 3.7; grid 1 px lines `#1A1E23` (= `hairline()` @ 0.5) at 31/63/125/250/500/1k/2k/4k/8k/16k and every 12 dB; axis labels 9.5 `text3`; **input** = closed polygon filled `hairline()` @ 0.7 with a 1 px `hairlineHi()` top edge; **output** = 1.5 px `text()` line, curved joins, no glow. Idle: `Play audio to see the spectrum` `font(12)` `text3` centred.
* Stereo width well (right 36 %, min 260): eyebrow `STEREO WIDTH PER BAND` + `CORR 1.00` eyebrow `text2`; eight rows: label 9.5 `text3` (52 px), 4 px track `hairline()` radius 2, fill `text2` growing from the centre (min 2 px), 1 px `text()` centre tick; correlation < 0 turns the centre tick `accent()`.
* MeterStrip never paints its own shadow (MixView does, 3.6) and uses no gradients so 30 Hz stays cheap.

### 5.8 Footer — `FooterBar` (64 px)
Fill `surface()`; seam groove at the top (seam y 0, light y 1). Groups separated by 1 px `hairline()` vertical rules 40 tall (y 12–52) at x 264, 544, 800.
* **INPUT** at x 16: eyebrow at y 14; row at y 30: compact knob 28 + value 46 wide + LED well 116 x 18 (4.12).
* **BYPASS / MATCH / METERS** 72 x 28 hairline at x 288 / 368 / 448, y 18; METERS on = active + lamp bar; BYPASS engaged = warning toggle; MATCH on = active + lamp bar, its `+1.2 dB` readout drawn as an eyebrow `text2` under the button at y 50 (the `A/B at equal loudness` caption moves to the tooltip).
* **Hint** `font(11)` `text3` at x 568, vertically centred, single line; hidden when width < 1000.
* **MIX** at x 824 (eyebrow + compact knob + `100 %`), **OUTPUT** at x 942 (eyebrow + compact knob + value + LED well).
* **Latency** as an eyebrow `0 MS LATENCY` / `12 MS LATENCY` right-aligned at x 1144 on the eyebrow row (y 14), `text3`, `text2` when non-zero.
Bounds in `FooterBar::resized` change accordingly (the group widths are listed above; keep member names).

### 5.9 Preset browser — `PresetBrowserPanel`
Top row y 64–88 (page-relative 8): MAIN VOCAL | AD-LIBS | USER segmented (cells 96 x 24, well track painted by the panel) at x 16; `NEW CHAIN` primary 96 x 28 and `SAVE AS USER PRESET` hairline 160 x 28 after a 16 px gap; `OPEN FOLDER` hairline (folder glyph + text) right-aligned; `DELETE` hairline/destructive appears to its left only when a user preset is selected.
Genre column 144 wide at x 16 from y 112: eyebrow `62 MAIN VOCAL PRESETS` above; rows 28 high `fontMedium(12.5)` `text2`; selected: label `text` + 2 px `accent()` bar at x 16–18 (no fill); hover label `text`.
Preset list = card (3.6) x 176..1144, list in a well inside (`reduced (8)`), rows 44 high, separated by 1 px `hairline()` from x+16 to right-16; name `fontMedium(13)` `text` at y 7, description `font(11.5)` `text2` at y 24 (ellipsised with a `GlyphArrangement` width check); FX count right-aligned eyebrow `13 FX` 9.5 `text3` (no chip); hover fill white @ 0.03; selected `raised()` fill + 2 px `accent()` bar on the left edge (x+4, y+8..h-8), name `text`; keyboard focus adds a 1 px `accent()` @ 0.55 outline; user presets show a 4 px `text3` dot before the name. Footer line shows the selected preset's description `font(11)` `text3`. Scrollbar 6 px.

### 5.10 Community — `CommunityPanel`
Identical row painter with author / downloads as eyebrows on line two; sync/upload buttons hairline, at most one primary (none if nothing is clearly primary); status messages `font(11)` `text3`; `Sent` confirmation may use `accent()`.

### 5.11 Analyze overlay — `AnalyzePanel`
Scrim `bg()` @ 0.72 over the editor (no blur). Card 760 x 536 centred, radius 8, `surface()`, outline `hairlineHi()`, `DropShadow (black @ 0.5, 32, {0, 12})` cached in `resized()`. Title row: 16 px logo mark + `ANALYZE` `fontTitle(20)`; intro `font(12)` `text2`. Stats: one row of seven cells separated by 1 px vertical hairlines, eyebrow label 9.5 `text3` + value `fontValue(22)` `text`. Seam groove under the stats. `SUGGESTIONS` eyebrow; rows 50 high separated by hairlines with a 2 x 20 px tick at the left in `categoryColour` of the suggested module (replaces the green dot; fall back to `accent()` when no module), name `fontMedium(13)`, body `font(12)` `text2`. Buttons: APPLY SUGGESTIONS primary left; LISTEN AGAIN, CLOSE hairline right.

### 5.12 Tune page — `TuneView` (token mapping; not part of this round's hero)
Page eyebrow `TUNE` + hint `font(11)` `text3`. Three cards (left 330, centre pitch graph, right 300, 8 px gaps). Left: KEY / SCALE / VOICE RANGE as eyebrow + 28-high recessed combos; FOLLOW MIDI NOTES hairline (active = raised + lamp bar); eyebrow `NOTES VOCALYST MAY SNAP TO · click to toggle`; keyboard 1 octave in a well (3.7): white keys `raised()` fill with 1 px `hairline()` radius 2, black keys `bg()` fill with a 1 px white @ 0.08 top edge, 60 % height; allowed white key = fill `text()` with `accentInk()` label, allowed black key = fill `text2()` with `accentInk()` label; forbidden = default fill with `text3` label; hover outline `hairlineHi()`; labels `fontMedium(10.5)`. NATURAL | TIGHT | HARD segmented 24 high. Legend `font(11)` `text3` with the keyword in `fontMedium` `text2`. PitchGraph: well; grid `#1A1E23`; note labels 9.5 `text3` right; `NO PITCH` eyebrow when silent; sung 1.5 px `text3`, corrected 1.5 px `accent()`, no glow; eyebrow `PITCH` with the swatch legend. Right card: eyebrow `CORRECTION` + power toggle 18; six standard knobs in a 2 x 3 grid of 128 x 120 cells, all orange arcs.

### 5.13 AutoKey window — `AutoKeyEditor` (420 x 330, shares the LookAndFeel)
Background gradient + light pool (3.4). Header: 28 px logo mark at (16, 12) + `VOCALYST AUTO KEY` as `fontWordmark(12)` eyebrow. Key display: card (3.6) x 16..404, 90 high, with a well inside; key name `fontTitle(44)` `text` centred, meta `font(12)` `text2` below. Confidence: 4 px `hairline()` track + `accent()` fill, radius 2, no halo. Chroma: `PITCH CLASS ENERGY` eyebrow; 12 bars in 4 px-radius `hairline()` tracks, fill `text2`, the winning pitch class `accent()`, labels 9.5 `text3` (winning `text`). Buttons row 28 high: SEND TO VOCALYST primary, AUTO SEND hairline (active = raised + lamp bar), RESET hairline. Status `font(11)` `text3`; `Sent …` in `accent()`.

---

## 6. Logo mark — `ui::drawLogoMark (juce::Graphics&, juce::Rectangle<float> box, juce::Colour leg, juce::Colour catalyst)`
A two-tone **V** on a 20 x 20 box (scale by `box.getWidth() / 20`):
```
left leg : Path line (3, 3) -> (10, 17), stroked 3.2 px, square caps, colour text()   #F2F4F6
right leg: Path line (17, 3) -> (10, 17), stroked 3.2 px, square caps, colour accent() #FF7A1F
```
The orange leg is the "catalyst". Draw the right leg second so the overlap at the apex is orange.
Sizes: 20 px header, 28 px AutoKey (inside a 36 px `raised()` rounded-square tile radius 6 with a hairline — the only place the mark sits on a tile), 16 px Analyze title, 16 px AlertWindow. Wordmark sits 8 px to its right. No other logo variants, no glow, no gradient on the mark.

---

## 7. State summary

| Element | Rest | Hover | Down / Drag | Active / Selected | Disabled |
|---|---|---|---|---|---|
| Knob | groove + 3 px orange arc, pointer `text`, value `text` | rim top white 0.18, lip brighter, well 0.9 | value text `accent` | editing: `raised` bg + 1 px `accent` outline | arc `text3` 0.6, flat cap, pointer/value `text3` |
| Hairline button | transparent + hairline, `text2` | `raised` + `hairlineHi`, `text` | `overlay` | `raised` + `text` + lamp bar | label 0.4 |
| Primary | `accent` / `accentInk` | `accentHover` | `accentDown` | — | 0.4 |
| Segmented cell | transparent, `text2` | outline `hairlineHi`, `text` | | raised face + lamp bar + `text` | |
| Tab | `text2` | `text` | | `text` + 2 px underline | |
| Power toggle | `text3` ring + glyph | `text2` | | fill `text`, glyph ink | 0.4 |
| Combo | well, `text` | outline `hairlineHi` | | open: outline `text` | text `text3` |
| Popup item | `text` | — | | highlighted: `raised` fill; ticked: accent check | `text3` 0.6 |
| Tile | `surface` + hairline | `hairlineHi`, x glyph shows, hand cursor | lifted shadow + `text` outline + accent insertion marker | `raised` + `text` outline | off: name `text3`, tick 33 % |
| List row | transparent | white 0.03 | | `raised` + 2 px accent bar | |
| Genre row | `text2` | `text` | | `text` + accent bar, no fill | |
| Key (Tune) | raised/ink | outline `hairlineHi` | | allowed: `text` / `text2` fill, ink label | |
| Meter | dark segments in well | | | clip: last 2 segments accent 1 s; peak-hold `text` 1 s | |
| BYPASS | hairline | | | accent label + accent 0.6 outline + lamp bar | |
| AUTO KEY | hairline | | | linked: 4 px accent dot before the label | |
| Focus | | | | 1 px `accent` outline inset 1 px | |

Transitions: colour fades of at most 120 ms (`juce::ComponentAnimator` or none); meters and arcs repaint at 30 Hz; tab switches are instant.

---

## 8. What NOT to do

1. No violet, cyan, green or rainbow anywhere; no second accent. If something needs colour, it needs orange within the budget (1.3) or it needs no colour.
2. No glow, halo, blur under arcs, text, LEDs, buttons or lines. Depth comes from the four-step stack, hairlines, wells, the cached card shadow and the knob cap shadow only.
3. No pills, no radius larger than 8 px (except the knob cap and toggles, which are circles).
4. No solid accent fill except the one primary button per screen; no accent text larger than a button label.
5. No category colour as a fill, arc, chip background or tile background — tick + code + eyebrow only.
6. No engraved/double-drawn text, brushing lines, machining rings, screws, wood, leather, chrome.
7. No `text3` on values, names or anything a user must read to operate; no text below 9.5 px.
8. No per-paint `DropShadow` on cards or on anything that repaints at 30 Hz; cache in `resized()`.
9. No image assets, no third-party libraries, no web views; `juce::Font (float)` and `Font::getStringWidth` are forbidden (use `FontOptions`, `GlyphArrangement::getStringWidth`).
10. No hand-typed category names/colours in UI code — always `categoryName()` / `categoryColour()` / `categoryCode()`.
11. No left-aligned void: a module card never shows more than one empty knob row (5.5 rule).
12. No layout off the 8 px grid, no fractional hairlines (0.5 px inset outlines, integer `fillRect` rules), no mixed-case button labels.

---

## 9. Implementation map (file by file, in order)

1. `Source/Core/ModuleRegistry.cpp` — six hex values in `categoryColour()`; add `categoryCode()` (+ declaration in the header).
2. `Source/Plugin/UI/VocalystLookAndFeel.h/.cpp` — tokens + aliases (1.1/1.2), font helpers (2.1), `CardShadow`, `KnobShadowCache`, `drawCard/drawWell/drawRaised/drawSeamH/drawLampBar`, glyph set + `drawLogoMark` (4.13/6), `ValueLabel`, `PillButton::Style`, all LnF overrides (4.1–4.11), `Knob::setCompact`, default `setColour` table (ComboBox bg transparent, PopupMenu highlight `raised`, TextEditor `raised`/`accent`, AlertWindow `overlay`/`hairlineHi`, ScrollBar thumb `hairlineHi`).
3. `Source/Plugin/VocalystEditor.cpp` — bg gradient + light pool; header 56 / footer 64.
4. `Source/Plugin/UI/HeaderBar.*` — 5.2 (preset window, tabs as `Style::Tab`, primary property on ANALYZE, linked dot).
5. `Source/Plugin/UI/MixView.*` — 5.3 layout, segmented track, card shadows for ModulePanel and MeterStrip, `seamLight` at y 0.
6. `Source/Plugin/UI/ChainStrip.*` — 5.4 (constants, tile paint, hover-x, insertion marker, `+ ADD` tile, count eyebrow).
7. `Source/Plugin/UI/ModulePanel.*` — 5.5 (card paint via helper, eyebrow line, grid 128 x 120, `preferredHeight`, `setChainPosition`, knobs get `colours::accent()`).
8. `Source/Plugin/UI/MeterStrip.*` — 5.7.
9. `Source/Plugin/UI/FooterBar.*` — 5.8 + `LevelMeter` ladder with peak hold (4.12).
10. `Source/Plugin/UI/MacroPanel.*` — 5.6.
11. `Source/Plugin/UI/PresetBrowserPanel.*`, `CommunityPanel.*`, `AnalyzePanel.*`, `TuneView.*` — 5.9–5.12.
12. `Source/AutoKey/AutoKeyEditor.*` — 5.13.

Verification: build `VocalystTests VocalystScreenshot` (single process), run the tests (ALL TESTS
PASSED), render all pages under xvfb and inspect `vocalyst_meters.png` first. Check: light pool
visible; `seamLight` lines visible; every arc orange; no violet/cyan/green pixel anywhere; tile
codes match `ModuleRegistry` (Gate = CLN); value+unit readouts baseline-aligned; the module card
is not a void; zero warnings with `-Wall -Wextra -Wshadow` (avoid reusing `r`, `g`, `bounds` in
nested lambdas inside `drawRotarySlider`).
