-- Melodic samples (voices, drops): a glass lantern on a post, lit in the color of each note's pitch.
local machine = require("world.machine")
local V = {}

function V.build(m)
  m.body = m:load("lantern")
  m.lamp = m:light(0, 1.8, 0, 1.0, 0.8, 0.5, 8)
  m.color = { 1.0, 0.8, 0.5 }
end

function V.note(m, ev) m.color = { machine.hue((ev.note % 12) / 12) } end

function V.update(m)
  local c, k = m.color, (m.active and 0.3 or 0.05) + m.level * 1.5 + m.pulse * 1.5
  m:tint(m.body, 0.7 + c[1] * 0.3, 0.7 + c[2] * 0.3, 0.7 + c[3] * 0.3, k * 0.25)
  m:shine(m.lamp, k, c[1], c[2], c[3])
end

return V
