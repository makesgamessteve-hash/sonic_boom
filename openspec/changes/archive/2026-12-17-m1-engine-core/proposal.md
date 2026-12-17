# Proposal

## Why
The game needs player input on every platform and a Lua layer that can be changed while the game runs. Both are prerequisites for movement (M3) and live coding (M6).

## What Changes
- Raw input state for keyboard, mouse, gamepad, and touch, readable from Lua (`sb.input.*`), plus input events forwarded to `main.event(e)`.
- `scripts/game/input.lua` maps raw input to game actions (move, look, jump, interact); bindings are plain Lua and can be edited.
- `scripts/lib/hot.lua` reloads changed Lua modules without restarting; a failed reload keeps the previous version.
- Scripts run in a sandbox (no `io`, no process control, requires resolve only inside the data folder).
- Test hooks for injecting input events and a virtual gamepad so game tests drive the real input path.

## Capabilities

### New Capabilities
- `input`: raw input access and action mapping.
- `scripting`: the Lua environment, sandbox, error handling, and hot reload.

### Modified Capabilities
None.

## Impact
New `src/input/`, additions to `src/app.c` and `src/script/`, new scripts under `data/scripts/lib` and `data/scripts/game`.
