## ADDED Requirements

### Requirement: Instruction limit
`sb.limit(fn, budget)` SHALL run `fn` and return its results, or fail with a message when it runs more than `budget` instructions, so an endless loop in a song file cannot freeze the game.

#### Scenario: Endless loop in a song
- **WHEN** a song file contains `while true do end`
- **THEN** loading fails with "instruction limit exceeded" and the game keeps running
