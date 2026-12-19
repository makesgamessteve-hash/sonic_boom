-- On-screen keyboard for the code editor in VR: point and pull the trigger on a key.
local widgets = require("ui.widgets")

local K = {
  rows = { "1234567890", "qwertyuiop", "asdfghjkl;", "zxcvbnm'/+", '"~[]{}()<>', "=,._-*|#?:" },
  shift = false,
}

-- Height in pixels the keyboard takes at the bottom of the panel (above the button bar).
function K.height()
  local s = widgets.scale()
  return (#K.rows + 1) * 22 * s + 34 * s
end

-- Draws the keys; type(text) inserts text, key(name) sends Backspace or Return.
function K.draw(type, key)
  local w, h = sb.gfx.screen()
  local s = widgets.scale()
  local kh = 20 * s
  local kw = math.floor(math.min(w / 10.5, 44 * s))
  local x0, y0 = (w - kw * 10) / 2, h - K.height()
  for r, row in ipairs(K.rows) do
    for i = 1, #row do
      local ch = row:sub(i, i)
      if K.shift then ch = ch:upper() end
      widgets.button(x0 + (i - 1) * kw, y0 + (r - 1) * (kh + 2 * s), kw - 2 * s, kh, ch, function() type(ch) end)
    end
  end
  local y = y0 + #K.rows * (kh + 2 * s)
  widgets.button(x0, y, kw * 2 - 2 * s, kh, "shift", function() K.shift = not K.shift end, K.shift)
  widgets.button(x0 + kw * 2, y, kw * 4 - 2 * s, kh, "space", function() type(" ") end)
  widgets.button(x0 + kw * 6, y, kw * 2 - 2 * s, kh, "del", function() key("Backspace") end)
  widgets.button(x0 + kw * 8, y, kw * 2 - 2 * s, kh, "enter", function() key("Return") end)
end

return K
