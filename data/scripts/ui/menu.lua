-- A vertical list menu: Up/Down choose, Return picks, Esc closes. items = { { label, action } }.
local M = { is_open = false, items = {}, sel = 1, title = "" }

function M.open(title, items)
  M.title, M.items, M.sel, M.is_open = title, items, 1, true
end

function M.close() M.is_open = false end

function M.key(e)
  local k = e.key
  if k == "Escape" then
    M.close()
  elseif k == "Up" then
    M.sel = (M.sel - 2) % #M.items + 1
  elseif k == "Down" then
    M.sel = M.sel % #M.items + 1
  elseif k == "Return" then
    M.close()
    M.items[M.sel][2]()
  elseif tonumber(k) and M.items[tonumber(k)] then
    M.close()
    M.items[tonumber(k)][2]()
  end
  return true
end

function M.draw()
  local w, h = sb.gfx.screen()
  local scale = math.max(1, math.floor(h / 360))
  local lh = 12 * scale
  local chars = #M.title
  for _, item in ipairs(M.items) do chars = math.max(chars, #item[1] + 2) end
  local pw, ph = (chars + 3) * 8 * scale, (#M.items + 3) * lh
  local x, y = (w - pw) / 2, (h - ph) / 2
  sb.gfx.rect(x, y, pw, ph, 0.02, 0.03, 0.05, 0.9)
  sb.gfx.text(x + lh, y + lh / 2, M.title, scale, 0.6, 0.7, 0.9)
  for i, item in ipairs(M.items) do
    local yy = y + (i + 1) * lh
    if i == M.sel then sb.gfx.rect(x + lh / 2, yy - scale * 2, pw - lh, lh, 0.2, 0.3, 0.5, 0.8) end
    sb.gfx.text(x + lh, yy, (i < 10 and i .. " " or "  ") .. item[1], scale, 0.9, 0.9, 0.85)
  end
end

return M
