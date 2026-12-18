-- Arpeggio: a voxel crystal cluster that lights up in the color of each note's pitch.
local machine = require("world.machine")
local V = {}

-- spikes: centre x, z, radius at the base, height (in voxels)
local SPIKES = { { 8, 8, 2.5, 22 }, { 5, 10, 1.6, 13 }, { 11, 6, 1.8, 15 }, { 10, 11, 1.3, 9 }, { 5, 5, 1.2, 8 } }

local function crystal(x, y, z)
  if y == 0 and math.abs(x - 8) < 6 and math.abs(z - 8) < 6 then return "dark" end
  for _, s in ipairs(SPIKES) do
    local r = s[3] * (1 - y / s[4])
    if (x - s[1]) ^ 2 + (z - s[2]) ^ 2 <= r * r then return "crystal" end
  end
end

function V.build(m)
  m.body = m:model("crystal", 16, 24, 0.15, crystal)
  m.lamp = m:light(0, 2.0, 0, 0.6, 0.8, 1.0, 7)
  m.color = { 0.6, 0.8, 1.0 }
end

function V.note(m, ev)
  m.color = { machine.hue((ev.note % 12) / 12) }
end

function V.update(m)
  local c, k = m.color, (m.active and 0.2 or 0.03) + m.pulse * 1.2
  m:tint(m.body, 0.6 + c[1] * 0.4, 0.6 + c[2] * 0.4, 0.6 + c[3] * 0.4, k)
  m:shine(m.lamp, k, c[1], c[2], c[3])
end

return V
