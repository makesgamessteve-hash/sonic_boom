# song-format Specification

## Purpose

Defines the song file format players read and write: Lua files using a small set of building functions and a compact pattern notation.

## Requirements

### Requirement: Song files
A song SHALL be a Lua file under `data/songs/` that calls `song{}`, `instrument "name" {}`, and `track "name" {}`, optionally using `preset(name, overrides)` and `knob(value, min, max)`; it runs without access to files, the operating system, or the game API.

#### Scenario: Sandboxed song
- **WHEN** a song file calls `os.exit()`
- **THEN** loading fails with an error and the game keeps running

### Requirement: Pattern notation
Patterns SHALL be strings where bars are separated by `|`, steps divide a bar evenly, and the symbols `~` (rest), `_` (hold), `x` (default note), `[ ]` (subdivision), `*n` (repeat), `< >` (alternate per cycle), `,` (chord), `?` (50% chance, deterministic) and `^` (accent) are supported, along with note names like `eb2` and MIDI numbers.

#### Scenario: Subdivision
- **WHEN** the pattern `"c4 [d4 e4] ~ ~"` is compiled for a 4-beat bar
- **THEN** it yields c4 at beat 0, d4 at 1, and e4 at 1.5

#### Scenario: Error location
- **WHEN** a pattern has an unclosed `[`
- **THEN** compiling fails with an error that names the position and the missing `]`

### Requirement: Live reload of songs
When the current song file changes, the game SHALL reload it; if it fails to load, the previous song SHALL keep playing and the error SHALL be available to the game.

#### Scenario: Broken save
- **WHEN** the song file is saved with an unknown instrument reference
- **THEN** the old song keeps playing and the error message names the track and instrument

### Requirement: World placement fields
The song format SHALL accept the optional track fields `at = { x, y, z }`, which places its machine, and `look = "name"`, which chooses its machine preset, and the optional section field `mood = "name"`, which chooses a mood other than the one with its own name.

#### Scenario: Mood override
- **WHEN** a section named "verse" sets `mood = "intro"`
- **THEN** the world takes the intro mood while that section plays
