# Proposal

## Why
Version 1.0 needs content to play and learn from, settings players expect, accessibility for players who cannot hear the music or are sensitive to flashing, and downloadable desktop builds.

## What Changes
- Samples: an instrument's `sample` may be a WAV path; sample presets (tom, shaker, gong, drop, vox, sampler) and five synthesized CC BY 4.0 samples.
- Voxel model files under `assets/models/` (plain Lua data), loaded by `machine:load(name)`; three new looks built from them: drum, gong, lantern; all three in the build palette.
- A tutorial song and three demo songs (Tidepool, Foundry, Lanterns), plus four new moods (calm, deep, storm, dusk).
- Settings (O, or "Settings" in the song menu): volume, look speed, graphics quality, less flashing, subtitles, key remapping, reset; saved in the user folder.
- Subtitles: the instruments you can hear now and their direction, and each new section.
- Less flashing: no camera shake, dim shockwave rings, softer note flashes and no bloom pumping.
- `release.yml`: a `v*` tag publishes zips for linux-x64, win-x64 and macos-universal with `data/` and the licenses. Version 1.0.0.
- Fix: loading a song restarted at beat 0 but the old song's patterns kept playing until the new song reached the old position.

## Capabilities

### New Capabilities
- `settings`: settings menu, persistence, remapping and accessibility options.

### Modified Capabilities
- `song-format`: sample instruments.
- `world`: model files and the shipped content.
- `build-deploy`: release zips.

## Impact
New `scripts/game/settings.lua`, `scripts/ui/subtitles.lua`, `scripts/visuals/{drum,gong,lantern}.lua`, `assets/models/*.lua`, `assets/sounds/*.wav`, `songs/{tutorial,tidepool,foundry,lanterns}`, `tools/gen_samples.py`, `tools/gen_models.py`, `.github/workflows/release.yml`; `music/player.lua` gains `set_volume`; `world/boom.lua` and `world/conductor.lua` gain a `reduced` flag; the version comes from CMake's project version.
