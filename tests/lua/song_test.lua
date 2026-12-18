local T = require("test")
local S = require("music.song")

local GOOD = [[
song { name = "t", bpm = 100, sections = { { name = "a", bars = 2 }, { name = "b", bars = 1 } } }
instrument "lead" (preset("lead", { cutoff = knob(500, 100, 2000) }))
instrument "raw" { wave = "sine" }
track "one" { instrument = "lead", pattern = "c4 d4", sections = { "a" } }
track "two" { instrument = "raw", pattern = "x", note = 48 }
print("song file says hi", unpack({ 1, 2 }))
]]

T.test("compiles a song", function()
  local s = assert(S.compile(GOOD))
  T.eq(s.name, "t"); T.eq(s.bpm, 100); T.eq(s.total_beats, 12)
  T.eq(#s.tracks, 2); T.eq(s.tracks[1].name, "one")
  T.eq(s.instruments.lead.cutoff.value, 500)
  T.eq(s.instruments.lead.wave, "square", "preset base kept")
  T.eq(#s.tracks[1].compiled.events, 2)
  T.eq(s.tracks[2].compiled.events[1].note, 48)
end)

T.test("knob defaults", function()
  local k = S.knob(3)
  T.eq(k.min, 0); T.eq(k.max, 6); T.ok(k.knob)
  T.eq(S.knob(0.2).max, 1)
end)

T.test("reports errors instead of breaking", function()
  local cases = {
    { "song {", "expected" },
    { "error('boom')", "boom" },
    { "instrument 'x' (preset('nope'))", "unknown preset" },
    { "track 'a' { instrument = 'x' }", "unknown instrument 'x'" },
    { "instrument 'i' {} track 'a' { instrument = 'i', pattern = 'c4 [' }", "track 'a'.*missing" },
    { "song { sections = { { name = 'a' } } }", "bars > 0" },
    { "song { sections = { { bars = 2 } } }", "needs a name" },
    { "instrument 'i' {} for n = 1, 33 do track('t' .. n) { instrument = 'i' } end", "at most 32" },
    { "os.exit()", "os" },
  }
  for _, c in ipairs(cases) do
    local s, err = S.compile(c[1])
    T.eq(s, nil, c[1])
    T.ok(tostring(err):find(c[2]), "'" .. tostring(err) .. "' should match " .. c[2])
  end
end)

T.test("loads song files from the data folder", function()
  local s = assert(S.load("songs/ember/song.lua"))
  T.eq(s.name, "Ember")
  T.ok(#s.tracks >= 4)
  local missing, err = S.load("songs/missing.lua")
  T.eq(missing, nil)
  T.ok(err:find("cannot read"))
end)

T.test("knobs know their place in the source, endless loops are stopped", function()
  local s = assert(S.compile([[
instrument "b" (preset("bass", {
  cutoff = knob(300, 50, 900), res = knob(0.2, 0, 1), drive = knob(0.1) }))
track "t" { instrument = "b", pattern = "c" }
]], "=k"))
  local knobs = S.knobs(s, s.tracks[1])
  T.eq(#knobs, 3)
  T.eq(knobs[1].param, "cutoff"); T.eq(knobs[1].knob.line, 2); T.eq(knobs[1].knob.nth, 1)
  T.eq(knobs[3].param, "res"); T.eq(knobs[3].knob.nth, 2)
  T.eq(knobs[2].knob.max, 1, "default range")
  T.eq(#S.knobs(s, { instrument = "missing" }), 0)
  local ok, err = S.compile("while true do end", "=loop")
  T.eq(ok, nil)
  T.ok(err:find("instruction limit"), err)
end)

return T.run()
