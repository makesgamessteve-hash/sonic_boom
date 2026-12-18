-- Pad: a fog machine; it breathes out mist as long as the pad is sounding.
local V = {}

function V.build(m)
  m:box(1.6, 0.9, 1.0, "dark")
  for i = -1, 1 do m:box(0.25, 0.5, 0.25, "metal", i * 0.5, 0.9, 0) end
  m.mist = m:effect("smoke", 0, 1.4, 0, {
    rate = 0, life = 7, life_spread = 2, vel = { 0, 0.3, 0 }, vel_spread = 0.5, spread = { 0.6, 0, 0.2 },
    accel = { 0.1, 0.02, 0.05 }, drag = 0.3, size = { 0.8, 4.5 },
    color0 = { 0.8, 0.75, 0.9, 0.25 }, color1 = { 0.85, 0.85, 0.95, 0 },
  })
  m.lamp = m:light(0, 1.6, 0, 0.6, 0.4, 0.9, 7)
end

function V.note() end

function V.update(m)
  sb.gfx.emitter_set(m.mist, { rate = m.active and 2 + m.level * 40 or 0 })
  m:shine(m.lamp, (m.active and 0.2 or 0.05) + m.level)
end

return V
