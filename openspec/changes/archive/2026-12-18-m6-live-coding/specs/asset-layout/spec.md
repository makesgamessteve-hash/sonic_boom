## ADDED Requirements

### Requirement: User folder
The game SHALL save files only to a user folder (`--user DIR`, default the platform preference path) and SHALL never write the data folder; a file in the user folder SHALL shadow the data file of the same path.

#### Scenario: Saved song shadows the original
- **WHEN** a script writes `songs/ember/song.lua`
- **THEN** later reads get the user copy and removing it restores the original
