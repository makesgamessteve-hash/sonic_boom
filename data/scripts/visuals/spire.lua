-- Hi-hat: a tall thin spire with a lamp at the top that flashes on every tick.
local V = {}

function V.build(m)
  for i = 0, 3 do m:box(0.9 - i * 0.18, 1.2, 0.9 - i * 0.18, i % 2 == 0 and "stone" or "metal", 0, i * 1.2, 0) end
  m.tip = m:box(0.25, 0.25, 0.25, "white", 0, 4.85, 0)
  m.lamp = m:light(0, 5.2, 0, 0.8, 0.9, 1.0, 7)
end

function V.note() end

function V.update(m)
  local k = (m.active and 0.3 or 0.05) + m.pulse * 2.5
  m:tint(m.tip, 1, 1, 1, k * 2)
  m:shine(m.lamp, k)
end

return V
