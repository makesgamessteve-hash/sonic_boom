-- Snare / clap: a pair of bellows; the plate slams down and blows a puff of dust on every hit.
local V = {}

function V.build(m)
  m:box(1.5, 0.7, 1.5, "wood")
  m.plate = m:box(1.6, 0.15, 1.6, "brass", 0, 0.7, 0)
  m.puff = m:effect("smoke", 0, 0.9, 0, {
    rate = 0, life = 1.2, life_spread = 0.3, vel = { 0, 0.5, 0 }, vel_spread = 1.2, accel = { 0, 0.2, 0 },
    size = { 0.3, 1.4 }, color0 = { 0.75, 0.7, 0.6, 0.5 }, color1 = { 0.8, 0.8, 0.8, 0 },
  })
  m.lamp = m:light(0, 1.6, 0, 0.9, 0.85, 1.0, 5)
end

function V.note(m) sb.gfx.burst(m.puff, 10) end

function V.update(m)
  m:move(m.plate, 1, 1, 1, -0.4 * m.pulse) -- slammed down on the hit, rising as the pulse fades
  m:shine(m.lamp, (m.active and 0.5 or 0.1) + m.pulse * 3)
end

return V
