local T = require("test")
local N = require("music.notation")

local function notes(c)
  local out = {}
  for _, e in ipairs(c.events) do out[#out + 1] = string.format("%g:%g:%g", e.beat, e.note, e.dur) end
  return table.concat(out, " ")
end

T.test("note names", function()
  T.eq(N.note_number("c4"), 60); T.eq(N.note_number("A4"), 69); T.eq(N.note_number("eb2"), 39)
  T.eq(N.note_number("f#3"), 54); T.eq(N.note_number("c", 5), 72); T.eq(N.note_number("c-1"), 0)
  T.eq(N.note_number("h2"), nil); T.eq(N.note_number("bb1"), 34); T.eq(N.note_number("b"), 71)
end)

T.test("steps divide the bar", function()
  local c = N.compile("c4 ~ e4 g4")
  T.eq(c.length, 4)
  T.eq(notes(c), "0:60:1 2:64:1 3:67:1")
end)

T.test("bars, holds, subdivisions, repeats, chords", function()
  T.eq(notes(N.compile("c4 _ _ ~ | [d4 e4] ~ ~ ~")), "0:60:3 4:62:0.5 4.5:64:0.5")
  T.eq(N.compile("x*4", { beats_per_bar = 2 }).length, 2)
  T.eq(notes(N.compile("x*4", { beats_per_bar = 2, default = 36 })), "0:36:0.5 0.5:36:0.5 1:36:0.5 1.5:36:0.5")
  T.eq(notes(N.compile("c4,e4 ~", { beats_per_bar = 2 })), "0:60:1 0:64:1")
  T.eq(notes(N.compile("36 [~ 40]", { beats_per_bar = 2 })), "0:36:1 1.5:40:0.5")
  T.eq(notes(N.compile("c d", { octave = 2, beats_per_bar = 2 })), "0:36:1 1:38:1")
end)

T.test("alternation grows the loop", function()
  local c = N.compile("<c4 e4 g4> ~", { beats_per_bar = 2 })
  T.eq(c.length, 6)
  T.eq(notes(c), "0:60:1 2:64:1 4:67:1")
  T.eq(N.compile("<a b> <c d e>").length, 24)
  T.eq(notes(N.compile("<c4*2 ~>", { beats_per_bar = 1 })), "0:60:0.5 0.5:60:0.5")
end)

T.test("accents, probability and empty bars", function()
  local c = N.compile("c4^ c4", { vel = 0.5, beats_per_bar = 2 })
  T.eq(c.events[1].vel, 1.0); T.eq(c.events[2].vel, 0.5)
  local maybe = N.compile("x?*64", { beats_per_bar = 1 })
  T.ok(#maybe.events > 10 and #maybe.events < 54, "about half of the steps play")
  T.eq(#N.compile("x?*64", { beats_per_bar = 1 }).events, #maybe.events, "deterministic")
  T.eq(#N.compile("").events, 0)
  T.eq(N.compile("| x").length, 8)
  T.eq(notes(N.compile("_ x", { beats_per_bar = 2 })), "1:60:1", "hold with nothing before is ignored")
end)

T.test("errors point at the problem", function()
  T.errors(function() N.compile("c4 [d4") end, "missing ']'")
  T.errors(function() N.compile("<c4") end, "missing '>'")
  T.errors(function() N.compile("<>") end, "empty")
  T.errors(function() N.compile("x*") end, "needs a number")
  T.errors(function() N.compile("c4 zz") end, "unknown note 'zz'")
  T.errors(function() N.compile("c4 ]") end, "unexpected")
end)

return T.run()
