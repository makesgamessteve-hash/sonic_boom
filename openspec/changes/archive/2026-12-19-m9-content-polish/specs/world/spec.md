## ADDED Requirements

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
