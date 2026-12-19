-- In-world overlay: crosshair, the aimed machine's knobs, key hints, song errors and messages.
local widgets = require("ui.widgets")
local H = {}

-- live is game/live.lua (aim, knob, toast); err is the current song error or nil.
function H.draw(live, err)
  local w, h = sb.gfx.screen()
  local s = math.max(1, math.floor(math.min(w, h) / 360))
  local lh = (live.touch.active and 20 or 10) * s -- finger-sized rows on touch screens
  sb.gfx.rect(w / 2 - s, h / 2 - 4 * s, 2 * s, 8 * s, 1, 1, 1, 0.7)
  sb.gfx.rect(w / 2 - 4 * s, h / 2 - s, 8 * s, 2 * s, 1, 1, 1, 0.7)
  local knobs, track = live.knobs()
  if track then
    local pw = 34 * 8 * s
    local x, y = math.max(4 * s, math.min(w / 2 + 12 * s, w - pw)), h / 2 + 8 * s -- stays on narrow screens
    sb.gfx.rect(x - 4 * s, y - 4 * s, pw, (#knobs + 2) * lh + 4 * s, 0.02, 0.03, 0.05, 0.75)
    sb.gfx.text(x, y, track.name .. " (" .. (track.look or "default") .. ")", s, 1, 0.8, 0.4)
    sb.gfx.text(x, y + lh, track.instrument .. ": " .. (track.pattern or "~"):sub(1, 26), s, 0.7, 0.75, 0.8)
    for i, k in ipairs(knobs) do
      local yy = y + (i + 1) * lh
      local kv = k.knob
      sb.gfx.text(x, yy, string.format("%-9s %7.4g", k.param:sub(1, 9), kv.value), s,
        i == live.knob and 1 or 0.7, i == live.knob and 0.8 or 0.7, i == live.knob and 0.4 or 0.7)
      -- a slider: a finger drags it on touch screens
      widgets.slider(x + 18 * 8 * s, yy - s, 14 * 8 * s, lh - 2 * s, (kv.value - kv.min) / math.max(1e-9, kv.max - kv.min),
        function(f) live.set(i, kv.min + f * (kv.max - kv.min)) end, i == live.knob)
    end
  end
  if not live.touch.active then
    sb.gfx.text(lh, h - lh - 2 * s, "Tab code  Q knob  wheel turn  B build  M songs  O settings", s, 0.6, 0.65, 0.7, 0.8)
  end
  if err then
    local line = tostring(err):match("[^\n]*")
    sb.gfx.rect(0, 0, w, lh + 4 * s, 0.45, 0.04, 0.04, 0.85)
    sb.gfx.text(lh, 2 * s, line:sub(1, math.floor(w / (8 * s)) - 3), s, 1, 0.85, 0.85)
  end
  if live.toast and live.toast_time > 0 then
    local tw = #live.toast * 8 * s
    sb.gfx.rect((w - tw) / 2 - 4 * s, h * 0.7 - 2 * s, tw + 8 * s, lh + 2 * s, 0.02, 0.03, 0.05, 0.75)
    sb.gfx.text((w - tw) / 2, h * 0.7, live.toast, s, 0.9, 0.95, 0.7, math.min(1, live.toast_time))
  end
end

return H
