## ADDED Requirements

### Requirement: Machine looks
Each track's machine SHALL be built by the preset `scripts/visuals/<look>.lua` named by the track's `look` (default `default`), which provides `build(machine)`, `note(machine, event)` and `update(machine, dt)`; a missing or broken preset SHALL be logged and replaced by the default look.

#### Scenario: Unknown look
- **WHEN** a track names a look that has no preset file
- **THEN** its machine uses the default look and the song keeps playing

### Requirement: Machines perform their track
Every note a track plays SHALL reach its machine's `note` function and set its pulse; each machine SHALL know its track's loudness and whether its track plays in the current section.

#### Scenario: Resting track
- **WHEN** the song is in a section where a track does not play
- **THEN** that track's machine is marked inactive and dims

### Requirement: Section moods and the travelling sun
Each section SHALL blend the world's sun, sky, fog and bloom toward its mood from `scripts/world/moods.lua`; the sun SHALL circle the sky once per loop of the song, and the bloom SHALL rise with the master loudness.

#### Scenario: Into the break
- **WHEN** the song enters the "break" section
- **THEN** within a few seconds the sun height reaches the break mood's sun height

### Requirement: Sonic boom
Each kick on the furnace machine SHALL send a glowing ring across the ground with a burst of dust, and the camera of a player the ring passes SHALL shake in proportion to the kick's velocity, less with distance.

#### Scenario: Shake near a kick
- **WHEN** a shockwave passes 3 m from the player
- **THEN** the camera shakes and the shake fades out after the ring is gone
