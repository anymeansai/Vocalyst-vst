# Vocalyst UI: theme system

Vocalyst keeps one layout and ships three skins. Every page reads its colours, radii and
materials from the active `Theme`, so a page never hard-codes a colour.

| Theme | Feel | Where it comes from |
| --- | --- | --- |
| **Brushed Metal** | Machined aluminium chassis with real brushed grain, bevelled cards with corner screws, chrome-collared knobs with soft-touch caps, amber LCD readouts and displays, engraved labels | hardware channel strips |
| **White** | Bright, rounded cards with soft shadows, black pills for the active state, indigo accent for arcs, primary buttons and traces | modern flat vocal plugins |
| **Dark** | The White layout in a dark room: near-black chassis, graphite cards, white pills, the same indigo accent | the White theme |

The user picks the theme in **Settings** (gear button). The choice is saved per computer in
`Vocalyst/settings.xml` and applies to every open Vocalyst and Auto Key window.

## Code map

| File | Role |
| --- | --- |
| `Source/Plugin/UI/VocalystLookAndFeel.h/.cpp` | `Theme` tokens, the three theme tables, `theme()` / `setTheme()`, drawing helpers, the `LookAndFeel` and the `Knob` / `PillButton` widgets |
| `Source/Core/Settings.h/.cpp` | per-machine settings (`juce::PropertiesFile`), broadcasts changes, reloads when another window saved the file |
| `Source/Plugin/UI/SettingsPanel.h/.cpp` | the settings overlay |
| `Source/Plugin/VocalystEditor.h/.cpp` | applies the theme and interface scale, listens to `Settings` |
| `Tests/Screenshot.cpp` | renders every page in every theme to PNG (`VocalystScreenshot <dir>`) |

## Tokens

`struct Theme` holds everything a page may need:

- surfaces: `bg`, `header`, `surface` (card), `surface2` (inset tile / row), `tile`, `border`
- text: `text`, `dim`
- accent: `accent` + `onAccent` (active pills), `accent2` (primary buttons, arcs, traces), `accentSoft`, `accentLine`
- controls: `on` (power lamp), `arc`, `track`, `cap1` / `cap2` (knob cap gradient), `pointer`
- meters: `meterLo` / `meterMid` / `meterHi`, `danger`, `ok`
- category colours: `cClean`, `cTone`, `cDyn`, `cColor`, `cMod`, `cSpace` (read through `categoryAccent (ModuleCategory)`)
- geometry: `cardRadius`, `pillRadius`, `tileRadius`
- flags: `metal` (chassis, screws, LCDs, engraving), `light` (shadow and overlay strength)

## Drawing helpers

Pages compose the look from these instead of drawing rectangles themselves:

- `drawWindowBackground` chassis or flat page background (drawn once by the editor's content component; pages leave it showing through)
- `drawBar` header / footer bar (with corner screws on metal)
- `drawPanel (g, bounds, screws)` card with shadow or bevel. **The parent page draws cards behind its child components** so the shadow is not clipped by the child's bounds.
- `drawSegmentTrack` the pill behind a group of buttons that carry the `"segment"` property (tabs, SIMPLE/ADVANCED, preset categories)
- `drawSectionLabel` tracked uppercase heading in `dim`
- `drawText` plain text, engraved (light under-stroke) on metal
- `drawLcdBox` + `lcdTextColour()` value readouts and displays: dark glass with amber text on metal, soft pill otherwise
- `drawLamp` power indicator
- `drawLogoMark` the V mark

Button variants are chosen by component properties, not by colour: `"primary"` (filled accent),
`"segment"` (member of a track), `"ghost"` (text only). `PillButton::setActive` marks tabs and
toggles as on.

## Rules for new UI

1. Read colours from `theme()` at paint time; never cache a `juce::Colour` in a member.
2. Fonts and label colours that are set once go in `lookAndFeelChanged()`, which the editor
   triggers on every theme switch.
3. Draw a new card from the parent page with `drawPanel`; keep card content inset at least
   24 px when the card has screws.
4. `Knob` takes an accent lambda (`[cat] { return categoryAccent (cat); }`) so the arc follows
   the theme.
5. Add every new page to `Tests/Screenshot.cpp` and check all three themes before committing.
