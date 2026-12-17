# Proposal

## Why
The look promised by Sonic Boom is "realistic, through a low-resolution lens": fog you can see light shafts in, fire that lights its surroundings, smoke, and water. M3 drew a lit world; M4 adds its atmosphere.

## What Changes
- Volumetric height fog, raymarched per pixel with shadowed sun light (light shafts), sky light, point-light glow and drifting wisps; it replaces the analytic fog and also covers water and the sky.
- Water: an infinite plane with analytic waves, Fresnel sky reflection, a shadowed sun glint, depth-based absorption and shore foam.
- Particles simulated in C and drawn as soft, camera-facing sprites: glowing (fire, sparks) or lit by sun, sky and lights (smoke); Lua defines emitters and presets.
- Bloom from the HDR image's mipmaps; quality tiers (fog steps, ambient occlusion); clouds made of noise and a horizon lit like the fog.
- Content: an evening environment, a sea around the island, fire, smoke and sparks on the furnace machine with a flickering light.

## Capabilities

### New Capabilities
None.

### Modified Capabilities
- `renderer`: atmosphere, water, particles, bloom and quality tiers.
- `world`: the island gets its environment, sea and fire.

## Impact
New `src/render/particles.{h,c}`, shaders `fog.frag`, `water.{vert,frag}`, `particle.{vert,frag}`, `data/scripts/world/effects.lua`. `sb_renderer_frame` takes the frame time. New Lua calls `sb.gfx.emitter`, `emitter_set`, `emitter_free`, `burst`; new `environment` fields `fog_noise` and `water`; new `settings` fields `bloom` and `quality`.
