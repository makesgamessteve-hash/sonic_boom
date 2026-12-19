-- Tom / percussion sampler: a wooden drum whose skin squashes on every hit and puffs dust.
local V = {}

function V.build(m)
  m.body = m:load("drum")
  m.puff = m:effect("dust", 0, 1.4, 0, { size = { 0.2, 0.7 } })
  m.lamp = m:light(0, 2.0, 0, 1.0, 0.75, 0.45, 5)
end

function V.note(m, ev) sb.gfx.burst(m.puff, math.floor(4 + 8 * ev.vel)) end

function V.update(m)
  local squash = 1 - 0.18 * m.pulse
  m:move(m.body, 1 + (1 - squash) * 0.5, squash, 1 + (1 - squash) * 0.5)
  m:shine(m.lamp, (m.active and 0.4 or 0.1) + m.pulse * 2.5)
end

return V
