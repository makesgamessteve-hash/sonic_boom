# Design

## Samples
The synth already plays samples by id. Song files name WAV paths instead; `song.validate` loads each path once per run (the synth never frees samples, so the cache keeps reloads from filling its 32 slots) and turns a missing file into an ordinary song error.

## Model files
Models are Lua tables (`size`, `legend`, `layers` of strings, bottom up), read with an empty environment so a model can hold data only. Plain text keeps them editable in any editor and diffable; `tools/gen_models.py` writes the shipped ones. No texture or sprite pipeline was added: the look stays palette materials on voxels, and particles remain the sprites.

## Settings
`game/settings.lua` keeps one table of values, writes it as `return { ... }` to `settings.lua` in the user folder, and pushes values into the modules that use them (`input`, `music.player`, `world.boom`, `world.conductor`, `ui.subtitles`). Unknown or broken entries fall back to defaults. Graphics quality defaults to "auto" (nil), so touch screens and VR keep their own lower tiers unless the player picks one. Remapping replaces an action's first key; the arrow keys, gamepad and touch controls keep working.

## Subtitles
Each frame the loudest active machines (up to four) are listed with an arrow for their side relative to the view; a section change shows for three seconds.

## Release
The release workflow builds each desktop platform with static SDL, then zips the binary next to `data/` (as built, including the manifest) and the license files; a final job creates the GitHub release from the tag.
