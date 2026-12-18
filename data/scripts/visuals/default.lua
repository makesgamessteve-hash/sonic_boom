-- Fallback look for tracks without a `look`: a pedestal with a glowing core that pulses with notes.
local V = {}

function V.build(m)
  m:box(1.6, 1.2, 1.6, "metal")
  m.core = m:box(0.6, 0.6, 0.6, "glow", 0, 1.3, 0)
  m.lamp = m:light(0, 1.8, 0, 1.0, 0.5, 0.2, 6)
end

function V.note() end

function V.update(m)
  local s = 1 + m.pulse * 0.4
  m:move(m.core, s, s, s)
  m:shine(m.lamp, (m.active and 1 or 0.2) * (0.6 + m.pulse * 2))
end

return V
