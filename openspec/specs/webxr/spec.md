# webxr Specification

## Purpose

Playing in a VR headset through WebXR: sessions, movement, pointing, knobs, the overlay panel and the keyboard.

## Requirements

### Requirement: VR sessions
The web build SHALL offer an "Enter VR" button when the browser supports immersive VR sessions; during a session the headset's frames SHALL drive the game, and ending the session SHALL return to the page's own loop.

#### Scenario: Enter and leave
- **WHEN** the player presses "Enter VR" and later "Exit VR"
- **THEN** the game runs on the headset's frames in between and on the page's frames afterwards

### Requirement: VR movement
In VR the left stick SHALL walk in the direction the head looks and the right stick SHALL turn the player in steps of 30 degrees, one step per flick.

#### Scenario: Snap turn
- **WHEN** the player flicks the right stick to the right and holds it
- **THEN** the view turns 30 degrees once

### Requirement: Pointing and knobs in VR
The right hand SHALL show a laser; the trigger SHALL select the machine it points at, press the panel button or slider it points at, and close an open menu when it points elsewhere. Holding the squeeze SHALL grab the selected knob so twisting the hand clockwise by half a turn sweeps it from minimum to maximum. A SHALL select the next knob, B SHALL open and close the code, X SHALL open the build palette and Y the song menu.

#### Scenario: Twist a knob
- **WHEN** the player points at the bass, squeezes and twists the hand clockwise
- **THEN** the bass's selected knob rises and its new value is written to the source

### Requirement: VR panel and keyboard
The 2D overlay SHALL appear on a panel above the left wrist while playing and in front of the player while a menu, the code or the step grid is open; the code view SHALL show a keyboard whose keys the laser presses.

#### Scenario: Type by laser
- **WHEN** the player opens the code with B and presses keys with the laser
- **THEN** the text appears at the cursor
