-- Step grid for touch: toggles the steps of a plain pattern ("x ~ x ~"). Each change calls the
-- apply function with the new pattern text, which is written into the song source.
local source = require("music.source")
local widgets = require("ui.widgets")

local G = { is_open = false, name = nil, steps = {}, on = "x", max = 16 }

-- Opens the grid for track name; false when its pattern needs the code editor.
function G.open(name, pattern)
  local steps = source.steps(pattern or "")
  if not steps then return false end
  G.name, G.steps, G.on, G.is_open = name, steps, "x", true
  for _, t in ipairs(steps) do
    if t ~= "~" then G.on = t break end
  end
  return true
end

function G.close() G.is_open = false end

function G.pattern() return table.concat(G.steps, " ") end

function G.toggle(i)
  G.steps[i] = G.steps[i] == "~" and G.on or "~"
  return G.pattern()
end

-- Doubles the steps without changing the rhythm: every step gets a rest after it.
function G.finer()
  if #G.steps * 2 > G.max then return nil end
  local out = {}
  for _, t in ipairs(G.steps) do out[#out + 1] = t; out[#out + 1] = "~" end
  G.steps = out
  return G.pattern()
end

function G.draw(apply)
  local w, h = sb.gfx.screen()
  local s = widgets.scale()
  local n = #G.steps
  local cell = math.floor(math.min((w - 16 * s) / n, 40 * s))
  local x0, y0 = (w - cell * n) / 2, h / 2 - cell
  sb.gfx.rect(x0 - 8 * s, y0 - 20 * s, cell * n + 16 * s, cell + 60 * s, 0.02, 0.03, 0.05, 0.85)
  sb.gfx.text(x0, y0 - 14 * s, G.name .. ": " .. G.pattern():sub(1, 40), s, 1, 0.8, 0.4)
  for i, t in ipairs(G.steps) do
    widgets.button(x0 + (i - 1) * cell + s, y0, cell - 2 * s, cell, t == "~" and "" or t:sub(1, 3),
      function() apply(G.toggle(i)) end, t ~= "~")
  end
  local bw = 64 * s
  widgets.button(x0, y0 + cell + 8 * s, bw, 24 * s, "finer", function()
    local p = G.finer()
    if p then apply(p) end
  end)
  widgets.button(x0 + cell * n - bw, y0 + cell + 8 * s, bw, 24 * s, "done", G.close)
end

return G
