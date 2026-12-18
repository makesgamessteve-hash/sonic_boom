-- Bass: a basin of glowing liquid that surges with every note and swells with the bass's loudness.
local V = {}

function V.build(m)
  m:box(2.4, 0.6, 0.3, "stone", 0, 0, 1.05)
  m:box(2.4, 0.6, 0.3, "stone", 0, 0, -1.05)
  m:box(0.3, 0.6, 1.8, "stone", 1.05, 0, 0)
  m:box(0.3, 0.6, 1.8, "stone", -1.05, 0, 0)
  m.liquid = m:box(1.8, 0.4, 1.8, "liquid", 0, 0, 0)
  m.steam = m:effect("smoke", 0, 0.6, 0, {
    rate = 0, life = 2, vel = { 0, 0.8, 0 }, vel_spread = 0.3, spread = { 0.7, 0, 0.7 },
    size = { 0.3, 1.2 }, color0 = { 0.8, 0.9, 0.95, 0.35 }, color1 = { 0.9, 0.9, 0.9, 0 },
  })
  m.lamp = m:light(0, 1.0, 0, 0.2, 0.8, 0.9, 6)
end

function V.note(m) sb.gfx.burst(m.steam, 4) end

function V.update(m)
  m:move(m.liquid, 1, 1 + m.level * 0.6 + m.pulse * 0.4, 1)
  m:tint(m.liquid, 1, 1, 1, m.active and m.pulse * 2 or 0)
  m:shine(m.lamp, (m.active and 0.6 or 0.1) + m.level * 2 + m.pulse)
end

return V
