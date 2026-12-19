# settings Specification

## Purpose

Player settings and accessibility: volume, look speed, graphics quality, key remapping, subtitles for the music and less flashing, saved in the user folder.

## Requirements

### Requirement: Settings menu
The game SHALL open a settings menu with O, or from the song menu, offering volume, look speed, graphics quality, less flashing, subtitles, key remapping and a reset to defaults, and SHALL save the settings in the user folder and load them at start.

#### Scenario: Settings survive a restart
- **WHEN** the player lowers the volume and starts the game again
- **THEN** the volume is still lowered

#### Scenario: Broken settings file
- **WHEN** the saved settings file is not valid
- **THEN** the game starts with the default settings

### Requirement: Key remapping
The player SHALL be able to bind each movement action to a key of their choice by pressing it; Escape SHALL cancel, and the arrow keys, gamepad and touch controls SHALL keep working.

#### Scenario: Remap forward
- **WHEN** the player picks "forward" in the keys menu and presses I
- **THEN** I walks forward

### Requirement: Subtitles for the music
With subtitles on, the screen SHALL name the instruments that are currently audible, loudest first, each with its direction from the player, and SHALL announce each new section.

#### Scenario: Instruments around the player
- **WHEN** the kick plays ahead of the player and the hat to the right
- **THEN** the subtitles read "[kick ^] [hat >]"

### Requirement: Less flashing
With less flashing on, the camera SHALL NOT shake, shockwave rings SHALL glow dimly, note flashes SHALL be softer and the bloom SHALL NOT pump with the loudness.

#### Scenario: Calm kick
- **WHEN** a kick's shockwave passes the player with less flashing on
- **THEN** the camera does not shake
