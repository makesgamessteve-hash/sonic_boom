# scripting Specification

## Purpose

Defines the Lua environment the game logic runs in: what scripts may access, how errors are handled, and how changed scripts are reloaded while playing.

## Requirements

### Requirement: Script sandbox
Scripts SHALL NOT have access to `io`, `dofile`, `loadfile`, `os.execute`, `os.exit`, `os.remove`, `os.rename`, `os.getenv`, or native module loading; `require` SHALL resolve modules only from `data/scripts/`.

#### Scenario: io is unavailable
- **WHEN** a script reads the global `io`
- **THEN** it is nil

### Requirement: Script errors are not fatal
An error raised by a script callback SHALL be logged with a traceback and the game SHALL keep running.

#### Scenario: Error in update
- **WHEN** `main.update` raises an error
- **THEN** the error and traceback are logged and the next frame runs normally

### Requirement: Hot reload
Watched script modules SHALL be reloaded when their file changes; when the new version fails to load, the previous version SHALL stay active and the error SHALL be recorded.

#### Scenario: Broken edit
- **WHEN** a watched module is saved with a syntax error
- **THEN** the old module keeps running and the reload error is available to the game

### Requirement: Instruction limit
`sb.limit(fn, budget)` SHALL run `fn` and return its results, or fail with a message when it runs more than `budget` instructions, so an endless loop in a song file cannot freeze the game.

#### Scenario: Endless loop in a song
- **WHEN** a song file contains `while true do end`
- **THEN** loading fails with "instruction limit exceeded" and the game keeps running
