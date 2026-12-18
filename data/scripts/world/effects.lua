-- Particle effect presets. Tweak freely: every field maps to sb.gfx.emitter (see docs in gfx_api.c).
local E = {}

E.presets = {
  fire = {
    rate = 70, life = 0.7, life_spread = 0.25, spread = { 0.25, 0.05, 0.25 },
    vel = { 0, 1.0, 0 }, vel_spread = 0.25, accel = { 0, 2.0, 0 }, drag = 1.5, turbulence = 3,
    size = { 0.8, 0.15 }, color0 = { 1.0, 0.55, 0.18, 1 }, color1 = { 0.9, 0.12, 0.02, 0 }, emissive = 8,
  },
  smoke = {
    rate = 10, life = 5, life_spread = 1.5, spread = { 0.2, 0.1, 0.2 },
    vel = { 0, 0.9, 0 }, vel_spread = 0.15, accel = { 0.25, 0.35, 0.1 }, drag = 0.5, turbulence = 0.8,
    size = { 0.6, 3.0 }, color0 = { 0.2, 0.19, 0.18, 0.55 }, color1 = { 0.45, 0.45, 0.47, 0 }, emissive = 0,
  },
  sparks = {
    rate = 6, life = 1.4, life_spread = 0.5, spread = { 0.15, 0, 0.15 },
    vel = { 0, 3.5, 0 }, vel_spread = 1.6, accel = { 0, -9.8, 0 }, drag = 0.3,
    size = { 0.07, 0.03 }, color0 = { 1.0, 0.8, 0.4, 1 }, color1 = { 1.0, 0.3, 0.05, 0 }, emissive = 14,
  },
  dust = {
    rate = 0, life = 1.2, life_spread = 0.4, spread = { 0.8, 0, 0.8 },
    vel = { 0, 1.2, 0 }, vel_spread = 2.5, accel = { 0, -1.5, 0 }, drag = 2,
    size = { 0.3, 1.0 }, color0 = { 0.55, 0.48, 0.38, 0.5 }, color1 = { 0.6, 0.55, 0.5, 0 },
  },
}

-- Starts a preset at (x, y, z); overrides replace preset fields. Returns the emitter id.
function E.spawn(name, x, y, z, overrides)
  local p = {}
  for k, v in pairs(assert(E.presets[name], "unknown effect " .. tostring(name))) do p[k] = v end
  for k, v in pairs(overrides or {}) do p[k] = v end
  p.pos = { x, y, z }
  return sb.gfx.emitter(p)
end

return E
