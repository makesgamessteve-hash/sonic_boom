-- Subtitles for the music: names the instruments you can hear now and where they are
-- (< left, > right, ^ ahead, v behind), and announces each new section.
local player = require("music.player")

local U = {
  enabled = false,
  max = 4,          -- instruments listed at once
  threshold = 0.08, -- loudness a track needs to be listed
  section = nil, section_time = 0,
}

player.on_section(function(sec)
  if sec then U.section, U.section_time = sec.name, 3 end
end)

local function side(m, px, pz, yaw)
  local dx, dz = m.x - px, m.z - pz
  local right = dx * math.cos(yaw) + dz * math.sin(yaw) -- yaw 0 looks along -z
  local ahead = dx * math.sin(yaw) - dz * math.cos(yaw)
  if math.abs(right) > math.abs(ahead) then return right > 0 and ">" or "<" end
  return ahead >= 0 and "^" or "v"
end

-- The caption line for machines heard by a listener at px, pz looking along yaw.
function U.caption(machines, px, pz, yaw)
  local heard = {}
  for _, m in ipairs(machines) do
    if m.active and m.level >= U.threshold then heard[#heard + 1] = m end
  end
  table.sort(heard, function(a, b) return a.level > b.level end)
  local out = {}
  for i = 1, math.min(U.max, #heard) do
    out[i] = "[" .. heard[i].track.name .. " " .. side(heard[i], px, pz, yaw) .. "]"
  end
  return table.concat(out, " ")
end

function U.draw(machines, px, pz, yaw, dt)
  if not U.enabled then return end
  U.section_time = math.max(0, U.section_time - dt)
  local w, h = sb.gfx.screen()
  local s = math.max(1, math.floor(math.min(w, h) / 360))
  local lines = { U.caption(machines, px, pz, yaw) }
  if U.section_time > 0 then table.insert(lines, 1, "- section: " .. U.section .. " -") end
  for i, line in ipairs(lines) do
    if line ~= "" then
      local tw, y = #line * 8 * s, h * 0.8 + (i - 1) * 11 * s
      sb.gfx.rect((w - tw) / 2 - 3 * s, y - 2 * s, tw + 6 * s, 11 * s, 0, 0, 0, 0.7)
      sb.gfx.text((w - tw) / 2, y, line, s, 1, 1, 1)
    end
  end
end

return U
