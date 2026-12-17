-- Mini-notation for patterns, compiled to note events.
--
--   "c2 ~ c2 eb2 | g1 ~ ~ bb1"   bars separated by |, steps split each bar evenly
--   ~      rest              _      hold the previous note one more step
--   x      default note      36     MIDI note number
--   [a b]  subdivide a step  a*3    repeat a step 3 times inside its slot
--   <a b>  alternate per cycle (the loop grows to cover every alternative)
--   c4,e4,g4  chord          a?     play with 50% chance   a^   accent
local N = {}

local SEMITONE = { c = 0, d = 2, e = 4, f = 5, g = 7, a = 9, b = 11 }

-- Returns a MIDI number for names like c4, eb2, f#3, c (default octave), or nil.
function N.note_number(tok, octave)
  local letter, acc, oct = tok:match("^([a-gA-G])([#b]?)(%-?%d*)$")
  if not letter then return nil end
  local n = SEMITONE[letter:lower()] + (acc == "#" and 1 or acc == "b" and -1 or 0)
  return 12 * ((tonumber(oct) or octave or 4) + 1) + n
end

local Parser = {}
Parser.__index = Parser

function Parser:error(msg)
  error(string.format("pattern error at %d: %s in \"%s\"", self.pos, msg, self.src), 0)
end
function Parser:peek() return self.src:sub(self.pos, self.pos) end
function Parser:skip() while self:peek():match("^%s$") do self.pos = self.pos + 1 end end

-- seq := step { step } until one of the stop characters
function Parser:seq(stop)
  local items = {}
  while true do
    self:skip()
    local c = self:peek()
    if c == "" or stop:find(c, 1, true) then break end
    items[#items + 1] = self:step()
  end
  return items
end

function Parser:step()
  local step = { node = self:atom(), rep = 1, prob = 1, vel = self.vel }
  while true do
    local c = self:peek()
    if c == "*" then
      local digits = self.src:match("^%d+", self.pos + 1)
      if not digits then self:error("'*' needs a number") end
      step.rep = tonumber(digits)
      self.pos = self.pos + 1 + #digits
    elseif c == "?" then step.prob = 0.5; self.pos = self.pos + 1
    elseif c == "^" then step.vel = 1.0; self.pos = self.pos + 1
    else return step end
  end
end

function Parser:atom()
  local c = self:peek()
  if c == "[" then
    self.pos = self.pos + 1
    local inner = self:seq("]")
    if self:peek() ~= "]" then self:error("missing ']'") end
    self.pos = self.pos + 1
    return { kind = "sub", items = inner }
  elseif c == "<" then
    self.pos = self.pos + 1
    local options = self:seq(">")
    if self:peek() ~= ">" then self:error("missing '>'") end
    if #options == 0 then self:error("empty '<>'") end
    self.pos = self.pos + 1
    self.cycles = self.cycles * #options // N.gcd(self.cycles, #options)
    return { kind = "alt", options = options }
  end
  local word = self.src:match("^[^%s%[%]<>|*?^]+", self.pos)
  if not word then self:error("unexpected '" .. c .. "'") end
  self.pos = self.pos + #word
  if word == "~" then return { kind = "rest" } end
  if word == "_" then return { kind = "hold" } end
  local notes = {}
  for part in word:gmatch("[^,]+") do
    local n = part == "x" and self.default or tonumber(part) or N.note_number(part, self.octave)
    if not n then self:error("unknown note '" .. part .. "'") end
    notes[#notes + 1] = n
  end
  return { kind = "note", notes = notes }
end

function N.gcd(a, b) while b ~= 0 do a, b = b, a % b end return a end

-- Deterministic pseudo-random in [0,1) from two numbers, so '?' is stable per cycle and step.
local function chance(cycle, beat)
  local h = math.sin(cycle * 12.9898 + beat * 78.233) * 43758.5453
  return h - math.floor(h)
end

local function eval_items(items, start, dur, cycle, out)
  if #items == 0 then return end
  local slot = dur / #items
  for i, step in ipairs(items) do
    local t0 = start + (i - 1) * slot
    local sub = slot / step.rep
    for r = 0, step.rep - 1 do
      local t = t0 + r * sub
      if step.prob >= 1 or chance(cycle, t) < step.prob then
        N.eval_node(step.node, step, t, sub, cycle, out)
      end
    end
  end
end

function N.eval_node(node, step, t, dur, cycle, out)
  if node.kind == "note" then
    out.last = {}
    for _, n in ipairs(node.notes) do
      local e = { beat = t, dur = dur, note = n, vel = step.vel }
      out[#out + 1] = e
      out.last[#out.last + 1] = e
    end
  elseif node.kind == "hold" then
    for _, e in ipairs(out.last or {}) do e.dur = e.dur + dur end
  elseif node.kind == "sub" then
    eval_items(node.items, t, dur, cycle, out)
  elseif node.kind == "alt" then
    eval_items({ node.options[cycle % #node.options + 1] }, t, dur, cycle, out)
  end -- rest: nothing
end

-- Compiles a pattern string. Options: beats_per_bar (4), octave (4), default (60), vel (0.8).
-- Returns { events = { {beat, dur, note, vel}, ... }, length = beats }.
function N.compile(src, opts)
  opts = opts or {}
  local p = setmetatable({ src = src, pos = 1, cycles = 1, octave = opts.octave or 4,
                           default = opts.default or 60, vel = opts.vel or 0.8 }, Parser)
  local bars = { p:seq("|") }
  while p:peek() == "|" do
    p.pos = p.pos + 1
    bars[#bars + 1] = p:seq("|")
  end
  local bpb = opts.beats_per_bar or 4
  local cycle_len = #bars * bpb
  local out = {}
  for cycle = 0, p.cycles - 1 do
    for b, items in ipairs(bars) do
      eval_items(items, cycle * cycle_len + (b - 1) * bpb, bpb, cycle, out)
    end
    out.last = nil
  end
  local events = {}
  for i = 1, #out do events[i] = out[i] end
  return { events = events, length = cycle_len * p.cycles }
end

return N
