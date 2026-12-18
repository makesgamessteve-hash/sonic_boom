## ADDED Requirements

### Requirement: World placement fields
The song format SHALL accept the optional track fields `at = { x, y, z }`, which places its machine, and `look = "name"`, which chooses its machine preset, and the optional section field `mood = "name"`, which chooses a mood other than the one with its own name.

#### Scenario: Mood override
- **WHEN** a section named "verse" sets `mood = "intro"`
- **THEN** the world takes the intro mood while that section plays
