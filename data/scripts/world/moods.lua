-- The look of the world per song section. A section uses the mood named by its `mood` field, or
-- the mood with its own name, or "day". sun_height is the sun's elevation in radians; the sun's
-- direction around the sky follows the song's progress.
return {
  day = {
    sun_height = 0.6, sun_color = { 3.0, 2.7, 2.3 }, sky = { 0.32, 0.45, 0.75 }, ground = { 0.16, 0.13, 0.1 },
    fog_color = { 0.6, 0.62, 0.68 }, fog_density = 0.008, fog_noise = 0.4, bloom = 0.4,
  },
  intro = { -- misty dawn
    sun_height = 0.12, sun_color = { 2.4, 1.5, 1.0 }, sky = { 0.25, 0.28, 0.45 }, ground = { 0.1, 0.08, 0.08 },
    fog_color = { 0.7, 0.65, 0.7 }, fog_density = 0.03, fog_noise = 0.7, bloom = 0.5,
  },
  build = { -- warm evening light
    sun_height = 0.3, sun_color = { 3.2, 2.2, 1.4 }, sky = { 0.3, 0.38, 0.6 }, ground = { 0.16, 0.12, 0.09 },
    fog_color = { 0.55, 0.55, 0.6 }, fog_density = 0.012, fog_noise = 0.5, bloom = 0.5,
  },
  drop = { -- blood-red sunset, everything glows
    sun_height = 0.1, sun_color = { 3.5, 1.2, 0.5 }, sky = { 0.25, 0.12, 0.18 }, ground = { 0.12, 0.06, 0.05 },
    fog_color = { 0.7, 0.45, 0.4 }, fog_density = 0.009, fog_noise = 0.6, bloom = 0.6,
  },
  ["break"] = { -- night
    sun_height = -0.2, sun_color = { 0.05, 0.06, 0.12 }, sky = { 0.02, 0.025, 0.06 }, ground = { 0.01, 0.01, 0.015 },
    fog_color = { 0.5, 0.5, 0.65 }, fog_density = 0.02, fog_noise = 0.6, bloom = 0.8,
  },
  calm = { -- clear bright noon
    sun_height = 0.9, sun_color = { 3.2, 3.0, 2.7 }, sky = { 0.35, 0.55, 0.85 }, ground = { 0.18, 0.16, 0.12 },
    fog_color = { 0.7, 0.78, 0.85 }, fog_density = 0.005, fog_noise = 0.3, bloom = 0.35,
  },
  deep = { -- the island sinks into teal water light
    sun_height = 0.5, sun_color = { 0.8, 1.8, 2.0 }, sky = { 0.05, 0.2, 0.25 }, ground = { 0.03, 0.08, 0.08 },
    fog_color = { 0.15, 0.45, 0.5 }, fog_density = 0.035, fog_noise = 0.8, bloom = 0.7,
  },
  storm = { -- grey thunderheads, heavy fog
    sun_height = 0.35, sun_color = { 1.2, 1.2, 1.4 }, sky = { 0.18, 0.19, 0.22 }, ground = { 0.08, 0.08, 0.08 },
    fog_color = { 0.35, 0.36, 0.4 }, fog_density = 0.04, fog_noise = 0.9, bloom = 0.5,
  },
  dusk = { -- violet twilight
    sun_height = 0.04, sun_color = { 2.2, 1.0, 1.6 }, sky = { 0.16, 0.1, 0.25 }, ground = { 0.06, 0.04, 0.07 },
    fog_color = { 0.45, 0.35, 0.55 }, fog_density = 0.015, fog_noise = 0.5, bloom = 0.7,
  },
}
