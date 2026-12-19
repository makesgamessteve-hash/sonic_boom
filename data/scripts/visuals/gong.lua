-- Gong / long hits: a brass disc in a wooden stand that swings and glows after each strike.
local V = {}

function V.build(m)
  m:load("gong_frame")
  m.disc = m:load("gong_disc", 0, 0.75, 0)
  m.glow = 0
  m.lamp = m:light(0, 1.8, 0.8, 1.0, 0.7, 0.3, 9)
end

function V.note(m, ev) m.glow = math.min(1.5, m.glow + ev.vel) end

function V.update(m, dt)
  m.glow = m.glow * math.exp(-(dt or 0) * 1.5) -- a gong rings on long after the hit
  m.disc.yaw = math.sin(m.time * 3) * 0.25 * m.glow
  m:move(m.disc)
  m:tint(m.disc, 1, 1, 1, m.glow * 0.8)
  m:shine(m.lamp, (m.active and 0.3 or 0.05) + m.glow * 2)
end

return V
