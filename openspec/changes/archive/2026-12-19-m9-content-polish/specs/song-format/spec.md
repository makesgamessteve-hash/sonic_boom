## ADDED Requirements

### Requirement: Sample instruments
An instrument's `sample` field MAY name a WAV file under `data/` or the user folder; it SHALL be loaded once and played at its own pitch for `x` and c4. A sample that cannot be loaded SHALL be a song error naming the instrument and the path.

#### Scenario: Sampler preset
- **WHEN** a song declares `instrument "tom" (preset("tom"))`
- **THEN** the tom track plays the tom.wav sample

#### Scenario: Missing sample
- **WHEN** an instrument names a WAV file that does not exist
- **THEN** the song does not load and the error names the instrument and the file
