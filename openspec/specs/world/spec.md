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
