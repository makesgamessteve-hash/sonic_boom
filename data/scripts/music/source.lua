-- Edits song source text. The source file is the truth: knobs turned in the world, machines placed
-- and sections added are written back into it, so code and world never disagree.
local S = {}

-- Splits text into lines; a final newline does not make an extra empty line, so join(lines(s)) == s.
function S.lines(src)
  local out = {}
  for line in (src:gsub("\r?\n$", "") .. "\n"):gmatch("(.-)\r?\n") do out[#out + 1] = line end
  return out
end

function S.join(lines) return table.concat(lines, "\n") .. "\n" end

-- Compact number formatting for knob values: 3 significant digits, no trailing zeros.
function S.number(v)
  local s = string.format("%.3g", v)
  if s:find("e") then s = string.format("%.0f", v) end
  return s
end

-- Rewrites the first argument of the nth knob( call on line. Returns the new source, or nil.
function S.set_knob(src, line, nth, value)
  local lines = S.lines(src)
  local text = lines[line]
  if not text then return nil end
  local count, done = 0, false
  lines[line] = text:gsub("(knob%(%s*)([%-%d%.eE]+)", function(head, old)
    count = count + 1
    if count ~= nth then return head .. old end
    done = true
    return head .. S.number(value)
  end)
  return done and S.join(lines) or nil
end

-- Line number from a Lua error message ("songs/x/song.lua:12: ..."), or nil.
function S.error_line(msg)
  return tonumber(tostring(msg):match(":(%d+):"))
end

-- Name of the track whose definition contains line (the nearest `track "name"` at or above it).
function S.track_at(src, line)
  local lines = S.lines(src)
  for i = math.min(line, #lines), 1, -1 do
    local name = lines[i]:match('^%s*track%s*"([^"]+)"')
    if name then return name end
    if i < line and lines[i]:match("^%S") and not lines[i]:match("^}") then return nil end
  end
end

-- Line where track name is defined, or nil.
function S.track_line(src, name)
  for i, l in ipairs(S.lines(src)) do
    if l:match('^%s*track%s*"([^"]+)"') == name then return i end
  end
end

-- Replaces the pattern string of track name. Returns the new source, or nil.
function S.set_pattern(src, name, pattern)
  local lines = S.lines(src)
  local first = S.track_line(src, name)
  for i = first or #lines + 1, #lines do
    if i > first and lines[i]:match("^%S") and not lines[i]:match("^}") then break end
    local new, n = lines[i]:gsub('(pattern%s*=%s*)"[^"]*"', function(head) return head .. '"' .. pattern .. '"' end, 1)
    if n == 1 then
      lines[i] = new
      return S.join(lines)
    end
  end
end

-- A pattern of plain steps ("x ~ d4 ~", at most 16) as a list, or nil when it uses more notation.
function S.steps(pattern)
  if not pattern:match("^[%w#~%s]+$") then return nil end
  local out = {}
  for t in pattern:gmatch("%S+") do out[#out + 1] = t end
  return #out > 0 and #out <= 16 and out or nil
end

-- Appends a new instrument and track; def = { name, preset, pattern, at = {x,y,z}, look, octave }.
function S.add_track(src, def)
  local at = string.format("{ %s, 0, %s }", S.number(def.at[1]), S.number(def.at[3]))
  return src:gsub("%s*$", "\n") .. string.format(
    '\ninstrument "%s" (preset("%s"))\ntrack "%s" {\n  instrument = "%s", pattern = "%s",%s\n  at = %s, look = "%s",\n}\n',
    def.name, def.preset, def.name, def.name, def.pattern,
    def.octave and (" octave = " .. def.octave .. ",") or "", at, def.look)
end

-- Inserts { name = name, bars = bars } at the end of the song's sections list, or returns nil when
-- the source has no `sections = {` (then the player adds it in the editor).
function S.add_section(src, name, bars)
  local start = src:find("sections%s*=%s*{")
  if not start then return nil end
  local open = src:find("{", start, true)
  local depth = 0
  for i = open, #src do
    local c = src:sub(i, i)
    if c == "{" then depth = depth + 1 elseif c == "}" then depth = depth - 1 end
    if depth == 0 then
      local before = src:sub(1, i - 1)
      local indent = before:match("\n(%s*){[^\n]*$") or "    "
      local sep = before:match("[,{]%s*$") and "" or ","
      local body = before:gsub("%s*$", "")
      local close_indent = before:match("\n([ \t]*)$") or ""
      return body .. sep .. "\n" .. indent .. string.format('{ name = "%s", bars = %d },', name, bars)
        .. "\n" .. close_indent .. src:sub(i)
    end
  end
  return nil
end

-- A fresh song with one drum machine, for "New song".
function S.template(name)
  return string.format([[
-- "%s" — a new Sonic Boom song. Walk to a machine and press Tab to edit, B to build more.
song {
  name = "%s",
  bpm = 120,
  key = "C minor",
  sections = {
    { name = "intro", bars = 4 },
  },
}

instrument "kick" (preset("kick"))
track "kick" {
  instrument = "kick", pattern = "x ~ x ~",
  at = { 0, 0, -6 }, look = "furnace",
}
]], name, name)
end

return S
