-- Song files: plain Lua run in a small sandbox with a few building functions.
--
--   song { name = "Ember", bpm = 124, sections = { { name = "intro", bars = 4 }, ... } }
--   instrument "bass" (preset("bass", { cutoff = knob(380, 40, 4000) }))
--   track "bass" { instrument = "bass", pattern = "d2 ~ d2 f2", sections = { "drop" } }
--   instrument "tom" (preset("sampler", { sample = "assets/sounds/tom.wav" }))
local presets = require("music.instruments")
local notation = require("music.notation")

local S = {
  budget = 5000000, -- instructions a song file may run while loading (stops endless loops)
}
local per_line = {} -- knobs seen so far on each source line during the current compile
local samples = {}  -- path -> synth sample id (or false); loaded once, the synth never frees samples

-- A tunable value. The synth uses .value; machines in the world show it as a knob. It remembers
-- its line and its position on that line, so turning it can rewrite the literal in the source.
function S.knob(value, min, max)
  local line = debug.getinfo(2, "l").currentline
  per_line[line] = (per_line[line] or 0) + 1
  return { knob = true, value = value, min = min or 0, max = max or math.max(1, value * 2),
           line = line, nth = per_line[line] }
end

-- The knobs of a track's instrument, sorted by parameter name: { { param = "cutoff", knob = k }, ... }
function S.knobs(song, track)
  local out = {}
  for param, v in pairs(song.instruments[track.instrument] or {}) do
    if type(v) == "table" and v.knob then out[#out + 1] = { param = param, knob = v } end
  end
  table.sort(out, function(a, b) return a.param < b.param end)
  return out
end

function S.preset(name, overrides)
  local base = presets[name]
  if not base then error("unknown preset '" .. tostring(name) .. "'", 2) end
  local def = {}
  for k, v in pairs(base) do def[k] = v end
  for k, v in pairs(overrides or {}) do def[k] = v end
  return def
end

-- The synth sample id of a WAV file under data/ (or the user folder), or nil when it cannot be loaded.
function S.sample(path)
  if samples[path] == nil then samples[path] = sb.audio.load_sample(path) or false end
  return samples[path] or nil
end

local SAFE = { "math", "string", "table", "pairs", "ipairs", "tostring", "tonumber", "select", "type",
               "next", "unpack", "error", "assert", "pcall" }

-- Compiles song source text. Returns the song table, or nil and an error message.
function S.compile(src, chunkname)
  local song = { name = "untitled", bpm = 120, beats_per_bar = 4, sections = {}, instruments = {}, tracks = {} }
  local env = { knob = S.knob, preset = S.preset, print = sb.log }
  for _, k in ipairs(SAFE) do env[k] = _G[k] end
  env.unpack = table.unpack
  function env.song(t)
    for k, v in pairs(t) do song[k] = v end
  end
  function env.instrument(name)
    return function(def) song.instruments[name] = def end
  end
  function env.track(name)
    return function(def)
      def.name = name
      song.tracks[#song.tracks + 1] = def
    end
  end
  local fn, err = load(src, chunkname or "=song", "t", env)
  if not fn then return nil, err end
  per_line = {}
  local ok, run_err = sb.limit(fn, S.budget)
  if not ok then return nil, tostring(run_err) end
  return S.validate(song)
end

-- Checks references and compiles patterns, so a broken song never reaches the synth.
function S.validate(song)
  if #song.tracks > 32 then return nil, "a song can have at most 32 tracks" end
  local total = 0
  for _, sec in ipairs(song.sections) do
    if type(sec.name) ~= "string" or (tonumber(sec.bars) or 0) <= 0 then
      return nil, "each section needs a name and bars > 0"
    end
    total = total + sec.bars
  end
  song.total_beats = total * song.beats_per_bar
  for name, def in pairs(song.instruments) do
    if type(def.sample) == "string" then -- a WAV path; "x" and c4 play it at its own pitch
      local id = S.sample(def.sample)
      if not id then return nil, string.format("instrument '%s': cannot load sample '%s'", name, def.sample) end
      def.sample = id
    end
  end
  for _, t in ipairs(song.tracks) do
    if not song.instruments[t.instrument] then
      return nil, string.format("track '%s' uses unknown instrument '%s'", t.name, tostring(t.instrument))
    end
    local ok, compiled = pcall(notation.compile, t.pattern or "~", {
      beats_per_bar = song.beats_per_bar, octave = t.octave, default = t.note, vel = t.vel })
    if not ok then return nil, string.format("track '%s': %s", t.name, compiled) end
    t.compiled = compiled
  end
  return song
end

function S.load(rel)
  local src, err = sb.read(rel)
  if not src then return nil, err end
  return S.compile(src, "@" .. rel)
end

return S
