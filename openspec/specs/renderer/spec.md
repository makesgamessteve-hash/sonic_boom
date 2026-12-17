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
