## ADDED Requirements

### Requirement: 2D overlay
Scripts SHALL draw rectangles and 8x8 bitmap text over the finished frame at window resolution with `sb.gfx.rect` and `sb.gfx.text`; text SHALL return its width in pixels.

#### Scenario: Text width
- **WHEN** a script draws a 5-character string at scale 2
- **THEN** `sb.gfx.text` returns 80
