# audio-engine Specification

## Purpose

Defines how Sonic Boom produces sound from song data: instruments, looping patterns, arrangement, analysis for visuals, and export.

## Requirements

### Requirement: Synthesized instruments
Each track SHALL play an instrument defined only by named parameters (oscillator waves, filter, envelopes, modulation, effects, optional sample); unknown parameter names and invalid values MUST be rejected with an error naming the field.

#### Scenario: Misspelled parameter
- **WHEN** a script defines an instrument with field `cutof`
- **THEN** an error "unknown instrument field 'cutof'" is raised and the previous instrument keeps playing

### Requirement: Looping patterns with quantized changes
Each track SHALL loop a list of note events; a new pattern SHALL take effect at the next multiple of the requested number of beats, so edits never interrupt the beat.

#### Scenario: Edit mid-bar
- **WHEN** a pattern is replaced at beat 1.5 with a quantum of 4
- **THEN** the old pattern plays until beat 4 and the new one from beat 4

### Requirement: Section arrangement
A song MAY define sections of whole bars that loop; a track SHALL only play notes whose start time falls in a section the track belongs to.

#### Scenario: Track enters in the second section
- **WHEN** a track belongs only to the second section
- **THEN** its notes are played only within the second section's beat range

### Requirement: Analysis for visuals
The engine SHALL provide the current beat and section, per-track loudness, master loudness and peak, an 8-band spectrum, and the notes played since the last query.

#### Scenario: Notes are reported
- **WHEN** the song plays notes and a script queries the note events
- **THEN** each note is reported once with its track, pitch, velocity, and beat

### Requirement: Deterministic and offline rendering
Without an audio device, the engine SHALL render audio in lockstep with game frames; songs SHALL be exportable to a WAV file in the user's data folder.

#### Scenario: Export
- **WHEN** a script exports 10 seconds named "demo"
- **THEN** `exports/demo.wav` in the user data folder contains 10 seconds of 48 kHz stereo audio

### Requirement: Output stays in range
The master output SHALL never exceed full scale.

#### Scenario: Loud input
- **WHEN** the mix is far above full scale
- **THEN** the output samples stay within [-1, 1]

### Requirement: Independent note log readers
`sb.audio.events(cursor)` SHALL return the notes logged since `cursor` and the new cursor, so several readers can follow the note log without taking events from each other; without a cursor it SHALL use a shared default cursor.

#### Scenario: Two readers
- **WHEN** the conductor reads the note log with its own cursor
- **THEN** a call to `sb.audio.events()` without a cursor still returns the same notes
