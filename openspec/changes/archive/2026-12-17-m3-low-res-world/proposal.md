# Proposal

## Why
The song needs a place to live. Before the world can react to music, the player must be able to walk around a lit 3D world, seen through the low-resolution lens that defines the game's look.

## What Changes
- A deferred OpenGL renderer that draws at a low internal resolution (default 270 lines) and scales up with sharp pixels: sun shadow map, ambient occlusion, sky and ground ambient light, up to 32 point lights, emissive materials, height fog, a procedural sky, tone mapping, ordered dithering and color quantization.
- Voxel grids with greedy meshing and per-vertex ambient occlusion, box meshes, a 255-entry material palette, and instances that place meshes in the world.
- Shaders as loose files under `data/assets/shaders/`, reloaded when they change; a missing or broken shader draws magenta instead of crashing.
- A Lua API `sb.gfx` for all of the above, plus test helpers `sb.test.screenshot` and `sb.test.shader`, and a `--screenshot FILE` option.
- Lua content: a voxel island, a placeholder machine per song track, and a first-person walker with jumping.

## Capabilities

### New Capabilities
- `renderer`: how the engine draws the world and what scripts can control.
- `world`: the island, the machines, and how the player moves.

### Modified Capabilities
None.

## Impact
New `src/render/`, `data/assets/shaders/`, `data/scripts/world/`, `data/scripts/game/player.lua`. `sb.gfx.clear_color` is removed; `sb.gfx.read_pixel` now uses a top-left origin.
