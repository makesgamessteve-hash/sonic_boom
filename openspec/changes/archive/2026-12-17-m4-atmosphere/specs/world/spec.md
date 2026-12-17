## ADDED Requirements

### Requirement: Island atmosphere
The island SHALL be set in an environment defined in `world/world.lua` (sun, sky, fog, sea), and effect presets in `world/effects.lua` SHALL provide fire, smoke and sparks; the kick track's "furnace" machine SHALL burn with all three and a flickering light.

#### Scenario: Furnace fire
- **WHEN** the "Ember" song is loaded
- **THEN** particles rise above the furnace machine and its light flickers
