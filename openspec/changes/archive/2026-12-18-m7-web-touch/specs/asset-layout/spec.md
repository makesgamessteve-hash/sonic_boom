## ADDED Requirements

### Requirement: Browser saves
In the browser the user folder SHALL be stored in IndexedDB, loaded before the game starts, and written after every save or removal.

#### Scenario: Reload keeps a song
- **WHEN** the player makes a new song and reloads the page
- **THEN** the song is still there

### Requirement: Song import and export
In the browser the song menu SHALL download the current song folder as a zip and import a song from a zip or a single `song.lua` file into the user folder; WAV exports SHALL download.

#### Scenario: Round trip
- **WHEN** the player downloads Ember and imports the zip as `sb-mysong.zip`
- **THEN** the song `sb-mysong` plays with Ember's source
