## ADDED Requirements

### Requirement: Touch controls
Touch mode SHALL turn on at start on devices whose main pointer is coarse and on the first touch. In touch mode a finger on the left half SHALL work as a movement stick, a drag on the right half SHALL turn the view, a short tap SHALL select the machine under it, and a button bar SHALL offer code, steps, build and songs. Touches SHALL NOT act as mouse clicks.

#### Scenario: Walk with the stick
- **WHEN** a finger touches the left half and slides up
- **THEN** the player walks forward until the finger lifts or is cancelled

#### Scenario: Tap a machine
- **WHEN** the player taps a machine
- **THEN** its knobs show and it stays selected while the player looks elsewhere

### Requirement: Touch editing
In touch mode knobs SHALL be draggable sliders, a step grid SHALL toggle the steps of plain patterns (at most 16 steps, written back to the song source), taps SHALL place the editor cursor and pick menu items, and the phone keyboard SHALL type into the editor.

#### Scenario: Toggle a step
- **WHEN** the player opens the snare's step grid and taps its first step
- **THEN** the snare pattern in the source becomes "x x ~ x"
