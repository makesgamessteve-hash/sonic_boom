## ADDED Requirements

### Requirement: Independent note log readers
`sb.audio.events(cursor)` SHALL return the notes logged since `cursor` and the new cursor, so several readers can follow the note log without taking events from each other; without a cursor it SHALL use a shared default cursor.

#### Scenario: Two readers
- **WHEN** the conductor reads the note log with its own cursor
- **THEN** a call to `sb.audio.events()` without a cursor still returns the same notes
