# world Specification

## Purpose

Defines the world the song lives in and how the player moves through it.

## Requirements

### Requirement: Island and machines
The game SHALL build a voxel island from a Lua script and place one machine per song track at the track's `at` position, rebuilding the machines whenever the song is reloaded.

#### Scenario: One machine per track
- **WHEN** the "Ember" song with six tracks is loaded
- **THEN** the world contains six machines, each with a point light

### Requirement: First-person movement
The player SHALL walk in the direction the camera faces, run, jump, and stay on the island surface, using the bindings in `game/input.lua`; clicking captures the mouse for looking around and Escape releases it.

#### Scenario: Walking forward
- **WHEN** the player faces +X and holds the forward key for half a second
- **THEN** the player moves about 2.5 metres along +X and stays on the ground

### Requirement: Island atmosphere
The island SHALL be set in an environment defined in `world/world.lua` (sun, sky, fog, sea), and effect presets in `world/effects.lua` SHALL provide fire, smoke and sparks; the kick track's "furnace" machine SHALL burn with all three and a flickering light.

#### Scenario: Furnace fire
- **WHEN** the "Ember" song is loaded
- **THEN** particles rise above the furnace machine and its light flickers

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

### Requirement: Voxel model files
Looks SHALL be able to build parts from voxel model files under `assets/models/`, plain data files of layers of characters mapped to palette materials, loaded without access to any functions and shared between machines.

#### Scenario: A drum from a file
- **WHEN** a track uses the drum look
- **THEN** its machine is built from `assets/models/drum.lua`

### Requirement: Shipped content
The game SHALL ship a commented tutorial song and at least three demo songs, all CC BY 4.0, each loading without errors and playing every one of its tracks, and drum, gong and lantern looks in the build palette.

#### Scenario: Every demo plays
- **WHEN** each shipped song is loaded and each of its sections played
- **THEN** every track is heard and no song error occurs
