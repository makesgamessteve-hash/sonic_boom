# Proposal

## Why
The world has to represent the song that is playing. Until now machines were placeholders and the sky never changed; M5 makes the world visibly perform the demo song.

## What Changes
- Machine looks as Lua presets in `scripts/visuals/<look>.lua` (build, note reaction, per-frame update), with helpers for box and voxel parts, lights and effects. Six looks for Ember (furnace, bellows, spire, pool, fog, crystal) plus a default.
- A conductor that sends every played note to its machine, feeds each machine its track's loudness, dims machines whose track rests in the current section, blends the world into a mood per section, circles the sun once per song loop, and drives bloom with the master loudness.
- The "sonic boom": each kick sends out a glowing ring and a cloud of dust, and shakes the camera of a nearby player.
- `sb.audio.events(cursor)` gives each reader its own position in the note log.

## Capabilities

### New Capabilities
None.

### Modified Capabilities
- `world`: machine looks, note and loudness reactions, section moods, travelling sun, shockwave.
- `audio-engine`: per-reader note log cursors.
- `song-format`: the `look` track field and `mood` section field.

## Impact
New `data/scripts/visuals/`, `world/{machine,palette,conductor,moods,boom}.lua`; `world/world.lua` reworked; `music/player.lua` gains `plays(track)`.
