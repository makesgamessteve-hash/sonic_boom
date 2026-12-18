-- Kick drum: a burning furnace. Every kick throws sparks and sends out the sonic boom shockwave.
local boom = require("world.boom")
local V = {}

function V.build(m)
  m:box(1.8, 1.0, 1.8, "metal")
  m:box(1.2, 0.7, 1.2, "dark", 0, 1.0, 0)
  m.fire = m:effect("fire", 0, 1.8, 0)
  m:effect("smoke", 0, 2.6, 0)
  m.sparks = m:effect("sparks", 0, 1.9, 0, { rate = 2 })
  m.lamp = m:light(0, 2.2, 0, 1.0, 0.45, 0.15, 8)
end

function V.note(m, ev)
  sb.gfx.burst(m.sparks, 15)
  boom.trigger(m.x, m.y, m.z, ev.vel)
end

function V.update(m)
  local flicker = math.sin(m.time * 23) * 0.3 + math.sin(m.time * 37) * 0.2
  m:shine(m.lamp, (m.active and 2.2 or 0.8) + flicker + m.pulse * 4)
  sb.gfx.emitter_set(m.fire, { rate = m.active and 70 or 20 })
end

return V
