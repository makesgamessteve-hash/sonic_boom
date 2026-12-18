# live-coding Specification

## Purpose

Composing inside the game: editing song code, turning knobs, building machines, managing songs and seeing errors, all written back to the song source.

## Requirements

### Requirement: Source is the single truth
Every change made in the game (knob values, new machines, new sections) SHALL be written into the song's source text, and the world SHALL be rebuilt from the reloaded source.

#### Scenario: Knob write-back
- **WHEN** the player turns a knob and lets it rest for 0.6 seconds
- **THEN** the knob's literal in the song source holds the new value and the reloaded song uses it

### Requirement: Knobs in the world
Aiming at a machine SHALL show its track, instrument, pattern and knobs; the mouse wheel or D-pad SHALL turn the selected knob within its range and the sound SHALL change at once.

#### Scenario: Turning a knob
- **WHEN** the player aims at the bass machine and scrolls the wheel
- **THEN** the bass cutoff changes immediately and stays within its minimum and maximum

### Requirement: In-world editor
Tab SHALL open the song source in an editor at the aimed track's line, with syntax colours, undo and redo; Ctrl+S (Cmd+S) SHALL save and reload the song, and Escape SHALL close the editor. The player SHALL not move while the editor or a menu is open.

#### Scenario: Edit and save
- **WHEN** the player types in the editor and presses Ctrl+S
- **THEN** the source is saved to the user folder and the song reloads

### Requirement: Building machines
B SHALL open a palette of machine types; picking one SHALL add an instrument and track with a unique name, placed 4 m in front of the player.

#### Scenario: Build a crystal
- **WHEN** the player picks the crystal entry
- **THEN** a track `crystal1` and its machine appear in front of the player

### Requirement: Song management
M SHALL open a song menu listing songs (current and changed songs marked) with entries to load a song, create a new song, save a copy, add a section, export the arrangement as WAV, and revert a changed song to its original.

#### Scenario: Revert
- **WHEN** the player reverts a changed song
- **THEN** the user copy is removed and the original song plays

### Requirement: Errors are visible
A song that fails to load SHALL leave the previous song playing, show its error in a banner and on its line in the editor, and mark the machine of the broken track with smoke and sparks until the error is fixed.

#### Scenario: Broken pattern
- **WHEN** a saved edit breaks the snare's pattern
- **THEN** the old snare keeps playing and the snare machine smokes
