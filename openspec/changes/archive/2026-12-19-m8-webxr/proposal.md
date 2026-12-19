# Proposal

## Why
Sonic Boom should be playable in a VR headset: walking through the song, pointing at machines and turning their knobs by hand. Meta Quest's browser is the target, so this runs on WebXR.

## What Changes
- An "Enter VR" button when the browser supports immersive VR; the headset's frame loop then drives the game.
- The renderer draws the low-resolution pipeline once per eye into the headset's framebuffer, with one shared shadow map, at 240 rows per eye and the light quality tier.
- The 2D overlay becomes a panel in the world: above the left wrist while playing, in front of the player while a menu, the code or the step grid is open.
- Controls: left stick walks where you look, right stick turns in 30 degree steps, the right hand's laser selects machines and presses panel buttons and sliders, squeeze-and-twist turns the selected knob, A next knob, B code, X build, Y songs, and a laser keyboard for the code.
- `sb.xr` (active, head, hand, panel), `sb.gfx.transform`, and `sb.test.xr`, a pretend headset for tests.

## Capabilities

### New Capabilities
- `webxr`: sessions, controls, panel and keyboard in VR.

### Modified Capabilities
- `renderer`: stereo rendering and the overlay panel.

## Impact
New `src/xr/xr.{c,h}`, `web/xr.js` (Emscripten JS library), `scripts/game/xr.lua`, `scripts/ui/keyboard.lua`, panel shaders; `sb_renderer_frame` renders a list of eyes; `game/input.lua` and `game/player.lua` read the hands and head.
