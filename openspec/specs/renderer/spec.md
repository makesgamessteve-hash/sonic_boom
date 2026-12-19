# renderer Specification

## Purpose

Defines how Sonic Boom draws its world: a physically motivated lighting model seen through a deliberately low-resolution, dithered lens, driven entirely from Lua.

## Requirements

### Requirement: Low-resolution lens
The renderer SHALL draw the scene at an internal height set by `sb.gfx.settings{height}` (default 270, clamped to 90..1080), with a width that follows the window's aspect ratio, and SHALL upscale it to the window with nearest-neighbor filtering after tone mapping, ordered dithering and color quantization.

#### Scenario: Changing the lens
- **WHEN** a script sets `sb.gfx.settings{ height = 135 }`
- **THEN** the next frame's `sb.gfx.stats().height` is 135

### Requirement: Lighting
The renderer SHALL light opaque geometry with a sun that casts filtered shadows, sky and ground ambient light reduced by screen-space and per-vertex ambient occlusion, up to 32 point lights, emissive materials, and height fog, and SHALL draw a procedural sky where there is no geometry.

#### Scenario: Emissive surfaces glow in the dark
- **WHEN** the sun, sky and ambient light are black and an instance has an emissive tint
- **THEN** that instance is visible on screen while its surroundings stay dark

### Requirement: Scene objects
Scripts SHALL create meshes from voxel grids or boxes, place any number of instances of a mesh with position, yaw, scale, tint and visibility, and manage point lights; freeing a mesh SHALL remove its instances, and invalid ids SHALL fail safely.

#### Scenario: Voxel mesh
- **WHEN** a script fills a voxel grid and calls `sb.gfx.mesh_voxels`
- **THEN** it gets a mesh id whose faces are merged greedily and shaded with per-vertex ambient occlusion

#### Scenario: Stale ids
- **WHEN** a script places an instance whose mesh was freed
- **THEN** the call returns false and nothing is drawn

### Requirement: Loose, reloadable shaders
Shaders SHALL be loaded from `data/assets/shaders/` and rebuilt when their files change; if a shader is missing or fails to build, the error SHALL be logged and the screen SHALL turn magenta instead of the game stopping.

#### Scenario: Missing shaders
- **WHEN** the game runs with a data folder that has no shaders
- **THEN** it keeps running and draws a magenta screen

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

### Requirement: 2D overlay
Scripts SHALL draw rectangles and 8x8 bitmap text over the finished frame at window resolution with `sb.gfx.rect` and `sb.gfx.text`; text SHALL return its width in pixels.

#### Scenario: Text width
- **WHEN** a script draws a 5-character string at scale 2
- **THEN** `sb.gfx.text` returns 80

### Requirement: Mobile quality tier
Touch mode SHALL switch the renderer to quality 0 and an internal height of 180 rows.

#### Scenario: Phone boot
- **WHEN** the game starts on a phone
- **THEN** the internal height is 180

### Requirement: Stereo rendering
During a VR session the renderer SHALL draw the scene once per eye with that eye's view and projection into the headset's framebuffer viewports, sharing one shadow map per frame, and SHALL draw the 2D overlay on a panel in the world instead of over the window.

#### Scenario: Two eyes
- **WHEN** a VR session is active
- **THEN** the frame statistics report two eyes and the panel
