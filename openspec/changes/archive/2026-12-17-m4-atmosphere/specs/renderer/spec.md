## ADDED Requirements

### Requirement: Volumetric fog
The renderer SHALL render height fog as a participating medium between the camera and the nearest surface (water included), lit by the shadowed sun so that light shafts appear, by sky light and by point lights, with optional drifting noise set by `fog_noise`.

#### Scenario: Fog in front of water
- **WHEN** fog is enabled and the camera looks across water
- **THEN** the fog ends at the water surface instead of at the sea floor

### Requirement: Water
Scripts SHALL be able to enable an infinite water plane with `sb.gfx.environment{ water = { level, color, clarity } }` and disable it with `water = false`; the water SHALL reflect the sky with a Fresnel falloff, show a shadowed sun glint, absorb light with depth and show foam where it is shallow.

#### Scenario: Turning water off
- **WHEN** a script sets `water = false`
- **THEN** the next frame shows the terrain or sky where the water was

### Requirement: Particles
Scripts SHALL create particle emitters with `sb.gfx.emitter{}` (position, spread, velocity, acceleration, drag, turbulence, rate, lifetime, size and color over life, emissive), change them with `sb.gfx.emitter_set`, spawn bursts with `sb.gfx.burst` and free them with `sb.gfx.emitter_free`; particles SHALL be sorted back to front, fade softly where they meet geometry, glow when emissive and otherwise be lit by sun, sky and point lights.

#### Scenario: Freed emitter
- **WHEN** an emitter is freed
- **THEN** it stops spawning, its live particles finish their lives, and `emitter_set` on its id returns false

### Requirement: Bloom and quality tiers
The renderer SHALL add bloom from the HDR image with a strength set by `settings{ bloom }`, and SHALL offer quality tiers 0 to 2 via `settings{ quality }` that trade fog steps and ambient occlusion for speed.

#### Scenario: Low quality
- **WHEN** a script sets `quality = 0`
- **THEN** ambient occlusion is skipped and the fog uses its fewest steps
