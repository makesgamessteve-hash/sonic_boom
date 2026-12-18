# Proposal

## Why
Sonic Boom is a live-coding game: the player has to compose and extend a song without leaving the world. Until M6 songs could only be changed in an external editor.

## What Changes
- An in-world code editor (Tab) with syntax colours, undo/redo and the error line marked; saving hot-reloads the song.
- Aiming at a machine shows its track and knobs; the mouse wheel or D-pad turns a knob, which changes the sound at once and rewrites the knob literal in the song source after a short rest.
- A build palette (B) places one of six machine types in front of the player by appending an instrument and track to the source.
- A song menu (M): load songs, new song, save as copy, add section, export WAV, revert to the original.
- A broken song keeps the old one playing, shows a red banner, and marks the broken track's machine with black smoke and red sparks.
- A user folder (`--user DIR`, default the SDL pref path) holds every change; the data folder is never written.
- A 2D overlay (`sb.gfx.rect`, `sb.gfx.text`, `sb.gfx.screen`) and `sb.limit`, which stops endless loops in song files.

## Capabilities

### New Capabilities
- `live-coding`: in-world editing, knobs, building, song management, error display.

### Modified Capabilities
- `asset-layout`: user folder overlay for saved files.
- `renderer`: 2D overlay.
- `scripting`: instruction-limited calls.

## Impact
New `src/render/overlay.{c,h}`, overlay shaders, `assets/fonts/font8x8.txt`; `src/core/vfs.c` gains a user root and write/list/remove; new `scripts/ui/{editor,menu,hud}.lua`, `scripts/game/live.lua`, `scripts/music/source.lua`. Extending the island's land is not part of this change.
