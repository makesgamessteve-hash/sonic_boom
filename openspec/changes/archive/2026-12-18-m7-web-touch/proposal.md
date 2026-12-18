# Proposal

## Why
The web build has to be fully playable on phones and tablets, and work made in the browser must not vanish when the tab closes.

## What Changes
- Saved songs live in IndexedDB (an IDBFS mount at `/user`), loaded before the game starts and written after every save.
- Songs download as a `.zip` of their folder and import from a `.zip` or a single `.lua`; exported WAVs download.
- Touch controls: a virtual stick on the left half, drag to look on the right half, tap a machine to select it, and a button bar (code, steps, build, songs; save, undo, keyboard, page up and down, close in the editor).
- Touch editing: knob sliders, a step grid for plain patterns, tap to place the editor cursor, and the phone keyboard through a hidden text field.
- Phones and the first touch switch to the light graphics tier.

## Capabilities

### New Capabilities
None.

### Modified Capabilities
- `input`: touch controls and touch editing.
- `asset-layout`: browser saves, song import and export.
- `renderer`: mobile quality tier.

## Impact
New `src/core/web.{c,h}` (`sb.web`), JavaScript services in `web/pre.js`; new `scripts/game/touch.lua`, `scripts/ui/{widgets,grid}.lua`; `sb.gfx.ray` takes window pixels like `sb.gfx.screen`.
