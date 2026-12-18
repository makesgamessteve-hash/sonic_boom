local T = require("test")
local S = require("music.source")

local SONG = [[
song {
  name = "t",
  sections = {
    { name = "a", bars = 4 },
    { name = "b", bars = 2 },
  },
}
instrument "bass" (preset("bass", { cutoff = knob(380, 60, 4000), fenv = knob(2, 0, 6) }))
track "bass" {
  instrument = "bass",
  pattern = "d ~",
}
]]

T.test("knob values are rewritten in place", function()
  local out = S.set_knob(SONG, 8, 2, 3.14159)
  T.ok(out:find("fenv = knob(3.14, 0, 6)", 1, true))
  T.ok(out:find("cutoff = knob(380, 60, 4000)", 1, true))
  out = S.set_knob(SONG, 8, 1, 1234.5)
  T.ok(out:find("knob%(123[45], 60"), "large values are written without exponent")
  T.eq(S.set_knob(SONG, 8, 3, 1), nil, "no third knob")
  T.eq(S.set_knob(SONG, 99, 1, 1), nil, "no such line")
  T.eq(S.number(0.5), "0.5"); T.eq(S.number(12000), "12000"); T.eq(S.number(-2), "-2")
end)

T.test("errors point at tracks", function()
  T.eq(S.error_line("songs/x/song.lua:12: boom"), 12)
  T.eq(S.error_line("no line"), nil)
  T.eq(S.track_at(SONG, 11), "bass")
  T.eq(S.track_at(SONG, 9), "bass")
  T.eq(S.track_at(SONG, 8), nil, "the instrument line is no track")
  T.eq(S.track_at(SONG, 3), nil)
  T.eq(S.track_line(SONG, "bass"), 9)
  T.eq(S.track_line(SONG, "nope"), nil)
end)

T.test("tracks and sections are added as source", function()
  local out = S.add_track(SONG, { name = "k2", preset = "kick", pattern = "x ~", at = { 1.5, 0, -2 }, look = "furnace" })
  T.ok(out:find('instrument "k2" (preset("kick"))', 1, true))
  T.ok(out:find('at = { 1.5, 0, -2 }, look = "furnace"', 1, true))
  out = S.add_track(SONG, { name = "b2", preset = "bass", pattern = "d", at = { 0, 0, 0 }, look = "pool", octave = 2 })
  T.ok(out:find("octave = 2", 1, true))
  out = S.add_section(SONG, "c", 8)
  T.ok(out:find('    { name = "b", bars = 2 },\n    { name = "c", bars = 8 },\n  },', 1, true), out)
  local inline = 'song { sections = { { name = "a", bars = 1 } } }'
  T.ok(S.add_section(inline, "z", 2):find('{ name = "a", bars = 1 },', 1, true))
  T.eq(S.add_section("song {}", "z", 2), nil)
  T.eq(S.add_section("song { sections = {", "z", 2), nil, "unbalanced")
  T.ok(S.template("x"):find('name = "x"', 1, true))
end)

T.test("patterns are rewritten per track; only plain patterns become steps", function()
  local out = S.set_pattern(SONG, "bass", "x ~ x x")
  T.ok(out:find('pattern = "x ~ x x"'))
  T.eq(S.set_pattern(SONG, "nope", "x"), nil)
  T.eq(S.set_pattern('track "a" {\n  instrument = "a",\n}\ntrack "b" { pattern = "x" }\n', "a", "y"), nil,
    "never reaches into the next track")
  T.eq(table.concat(S.steps("x ~ d4 c#5"), ","), "x,~,d4,c#5")
  T.eq(S.steps("[x x] ~"), nil)
  T.eq(S.steps(""), nil)
  T.eq(S.steps(string.rep("x ", 17)), nil)
end)

return T.run()
