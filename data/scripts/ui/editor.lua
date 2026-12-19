-- In-world code editor for song files: Lua highlighting, undo/redo, the error line marked in red.
-- Ctrl+S saves (into the user folder; the song reloads from the next bar), Esc closes.
local source = require("music.source")

local E = {
  reserve = 0, -- pixels at the bottom kept free (the VR keyboard)
  is_open = false, lines = { "" }, row = 1, col = 1, top = 1, undo = {}, redo = {}, page = 20 }

local KEYWORDS = {}
for w in ("and break do else elseif end false for function goto if in local nil not or repeat return then true until while")
  :gmatch("%a+") do KEYWORDS[w] = true end
local DSL = { song = true, instrument = true, track = true, preset = true, knob = true }

E.colors = {
  text = { 0.85, 0.85, 0.8 }, keyword = { 0.95, 0.55, 0.35 }, dsl = { 0.45, 0.8, 1.0 },
  string = { 0.6, 0.9, 0.45 }, number = { 1.0, 0.8, 0.35 }, comment = { 0.5, 0.5, 0.55 },
}

-- Splits a line into { text, color } segments for highlighting.
function E.tokens(line)
  local out, i = {}, 1
  local function add(j, kind) out[#out + 1] = { line:sub(i, j), E.colors[kind] }; i = j + 1 end
  while i <= #line do
    local c = line:sub(i, i)
    if line:sub(i, i + 1) == "--" then
      add(#line, "comment")
    elseif c == '"' or c == "'" then
      local j = i + 1
      while j <= #line and line:sub(j, j) ~= c do j = j + (line:sub(j, j) == "\\" and 2 or 1) end
      add(math.min(j, #line), "string")
    elseif c:match("%d") then
      add(select(2, line:find("^[%w%.]*", i)), "number")
    elseif c:match("[%a_]") then
      local j = select(2, line:find("^[%w_]*", i))
      local w = line:sub(i, j)
      add(j, KEYWORDS[w] and "keyword" or DSL[w] and "dsl" or "text")
    else
      add(i, "text")
    end
  end
  return out
end

function E.open(path, line)
  E.path = path
  E.lines = source.lines(sb.read(path) or "")
  E.row, E.col, E.top = math.max(1, math.min(line or 1, #E.lines)), 1, 1
  E.undo, E.redo, E.dirty, E.message = {}, {}, false, nil
  E.is_open = true
  sb.input.text_input(true)
end

function E.close()
  E.is_open = false
  sb.input.text_input(false)
end

function E.text() return source.join(E.lines) end

local function state() return { lines = { table.unpack(E.lines) }, row = E.row, col = E.col } end
local function restore(s) E.lines, E.row, E.col = s.lines, s.row, s.col end

local function snapshot()
  E.undo[#E.undo + 1] = state()
  if #E.undo > 200 then table.remove(E.undo, 1) end
  E.redo = {}
  E.dirty = true
end

local function clamp()
  E.row = math.max(1, math.min(E.row, #E.lines))
  E.col = math.max(1, math.min(E.col, #E.lines[E.row] + 1))
end

-- Inserts text (may contain newlines) at the cursor.
function E.insert(t)
  snapshot()
  local line = E.lines[E.row]
  local after = line:sub(E.col)
  local segs = source.lines(t .. "\n")
  E.lines[E.row] = line:sub(1, E.col - 1) .. segs[1]
  for i = 2, #segs do table.insert(E.lines, E.row + i - 1, segs[i]) end
  E.row = E.row + #segs - 1
  E.col = #E.lines[E.row] + 1
  E.lines[E.row] = E.lines[E.row] .. after
end

-- Text from the phone keyboard, where "\b" is a backspace.
function E.type(text)
  local first = true
  for part in ((text or "") .. "\b"):gmatch("(.-)\b") do
    if not first then E.key({ key = "Backspace" }) end
    first = false
    if part ~= "" then E.insert(part) end
  end
end

function E.save()
  local ok, err = sb.write(E.path, E.text())
  E.dirty = not ok
  E.message = ok and "saved" or err
  return ok
end

local function step(from, to)
  if #from == 0 then return end
  to[#to + 1] = state()
  restore(table.remove(from))
  E.dirty = true
end

local MOVES = {
  Left = function()
    if E.col > 1 then E.col = E.col - 1 elseif E.row > 1 then E.row = E.row - 1; E.col = #E.lines[E.row] + 1 end
  end,
  Right = function()
    if E.col <= #E.lines[E.row] then E.col = E.col + 1 elseif E.row < #E.lines then E.row, E.col = E.row + 1, 1 end
  end,
  Up = function() E.row = E.row - 1 end,
  Down = function() E.row = E.row + 1 end,
  PageUp = function() E.row = E.row - E.page end,
  PageDown = function() E.row = E.row + E.page end,
  Home = function() E.col = 1 end,
  End = function() E.col = #E.lines[E.row] + 1 end,
}

local EDITS = {
  Backspace = function()
    if E.col > 1 then
      snapshot()
      local l = E.lines[E.row]
      E.lines[E.row] = l:sub(1, E.col - 2) .. l:sub(E.col)
      E.col = E.col - 1
    elseif E.row > 1 then
      snapshot()
      E.col = #E.lines[E.row - 1] + 1
      E.lines[E.row - 1] = E.lines[E.row - 1] .. table.remove(E.lines, E.row)
      E.row = E.row - 1
    end
  end,
  Delete = function()
    local l = E.lines[E.row]
    if E.col <= #l then
      snapshot()
      E.lines[E.row] = l:sub(1, E.col - 1) .. l:sub(E.col + 1)
    elseif E.row < #E.lines then
      snapshot()
      E.lines[E.row] = l .. table.remove(E.lines, E.row + 1)
    end
  end,
  Return = function() E.insert("\n" .. E.lines[E.row]:match("^%s*")) end, -- keeps the indentation
  Tab = function() E.insert("  ") end,
}

-- Handles a key_down event; every key is taken while the editor is open.
function E.key(e)
  local k = e.key
  if e.ctrl then
    if k == "S" then E.save() elseif k == "Z" then step(E.undo, E.redo) elseif k == "Y" then step(E.redo, E.undo) end
  elseif k == "Escape" then
    E.close()
  elseif MOVES[k] then
    MOVES[k]()
  elseif EDITS[k] then
    EDITS[k]()
  end
  clamp()
  return true
end

-- Moves the cursor to the character under pixel (px, py) (touch).
function E.tap(px, py)
  local l = E.layout
  if not l then return end
  E.row = E.top + math.floor((py - l.y) / l.lh)
  E.col = math.floor((px - l.x) / l.ch) + 1
  clamp()
end

-- Draws the editor; err is the current song error (its line is marked) or nil.
function E.draw(err)
  local w, h = sb.gfx.screen()
  local scale = math.max(1, math.floor(math.min(w, h) / 360))
  local ch, lh = 8 * scale, 10 * scale
  local x0, y0 = ch, ch
  local cols = math.floor((w - 2 * x0) / ch) - 5
  E.page = math.max(1, math.floor((h - 2 * y0 - E.reserve) / lh) - 4)
  if E.row < E.top then E.top = E.row end
  if E.row >= E.top + E.page then E.top = E.row - E.page + 1 end
  E.layout = { x = x0 + 5 * ch, y = y0 + 2 * lh, ch = ch, lh = lh }
  local err_line = err and source.error_line(err)
  sb.gfx.rect(x0 / 2, y0 / 2, w - x0, h - y0, 0.02, 0.03, 0.05, 0.88)
  sb.gfx.text(x0, y0, E.path .. (E.dirty and " *" or "") .. "   Ctrl+S save  Ctrl+Z undo  Esc close", scale, 0.6, 0.7, 0.9)
  for i = E.top, math.min(#E.lines, E.top + E.page - 1) do
    local y = y0 + (i - E.top + 2) * lh
    if i == err_line then sb.gfx.rect(x0, y - scale, w - 2 * x0, lh, 0.5, 0.05, 0.05, 0.8) end
    sb.gfx.text(x0, y, string.format("%4d", i), scale, 0.35, 0.35, 0.4)
    local x = x0 + 5 * ch
    for _, t in ipairs(E.tokens(E.lines[i]:sub(1, cols))) do
      x = x + sb.gfx.text(x, y, t[1], scale, t[2][1], t[2][2], t[2][3])
    end
    if i == E.row and math.floor(sb.time() * 2) % 2 == 0 then
      sb.gfx.rect(x0 + (4 + E.col) * ch, y - scale, scale, lh, 1, 1, 1, 0.9)
    end
  end
  local status = err or E.message
  if status then
    local first = tostring(status):match("[^\n]*"):sub(1, cols + 4)
    sb.gfx.text(x0, h - y0 - lh, first, scale, err and 1 or 0.6, err and 0.4 or 0.9, err and 0.4 or 0.6)
  end
end

return E
