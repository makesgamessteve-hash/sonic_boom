# input Specification

## Purpose

Gives scripts access to keyboard, mouse, gamepad, and touch input, and maps it to game actions that players can rebind by editing Lua.

## Requirements

### Requirement: Raw input access
Scripts SHALL be able to read key state by name, mouse movement and wheel since the last frame, gamepad axes and buttons, and the list of active touches.

#### Scenario: Key held
- **WHEN** the W key is pressed
- **THEN** `sb.input.down("W")` returns true until it is released

#### Scenario: Per-frame deltas reset
- **WHEN** the mouse moves during a frame
- **THEN** `sb.input.mouse()` reports that movement during the frame, and zero in the next frame if it did not move

### Requirement: Input events reach scripts
Key, text, mouse button, touch, and gamepad button events SHALL be passed to the `event` function of the main script as tables with a `type` field.

#### Scenario: Text typed
- **WHEN** the player types "a" while text input is active
- **THEN** `main.event` receives `{ type = "text", text = "a" }`

### Requirement: Action mapping in Lua
Movement and look actions SHALL be computed by a Lua script from configurable bindings, combining keyboard, mouse, and gamepad, with diagonal movement no faster than straight movement.

#### Scenario: Diagonal movement normalized
- **WHEN** forward and right are both held
- **THEN** the move vector has length 1
