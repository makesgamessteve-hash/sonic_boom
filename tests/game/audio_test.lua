local T = require("test")
local player = require("music.player")
local main = require("main")

T.test("demo song plays with sound and note events", function()
  T.frames(90)
  local a = sb.audio.analysis()
  T.ok(a.rms > 0.01, "audible")
  T.eq(#a.bands, 8); T.eq(#a.tracks, 32)
  T.near(a.bpm, 124, 1e-6)
  local ev = sb.audio.events()
  T.ok(#ev > 0, "notes were played")
  T.ok(ev[1].track >= 1 and ev[1].note > 0 and ev[1].vel > 0 and ev[1].beat >= 0)
  T.eq(player.section.name, "intro")
  T.eq(player.track("pad").instrument, "pad")
  T.eq(player.track("nope"), nil)
end)

T.test("sections advance and listeners hear about it", function()
  local seen
  player.on_section(function(sec) seen = sec and sec.name end)
  sb.audio.seek(16.5)
  T.frames(2)
  T.eq(seen, "build")
  local beat, section = sb.audio.beat()
  T.ok(beat > 16.5); T.eq(section, 2)
end)

T.test("audio API validates its input", function()
  T.errors(function() sb.audio.instrument(1, { cutof = 3 }) end, "unknown instrument field 'cutof'")
  T.errors(function() sb.audio.instrument(1, { wave = "zigzag" }) end, "bad value")
  T.errors(function() sb.audio.instrument(1, { wave = 3 }) end, "bad value")
  T.errors(function() sb.audio.instrument(1, { cutoff = "high" }) end, "must be a number")
  T.errors(function() sb.audio.instrument(1, { cutoff = { value = "x" } }) end, "must be a number")
  T.errors(function() sb.audio.instrument(1, { [1] = 2 }) end, "unknown instrument field")
  T.errors(function() sb.audio.instrument(40, {}) end, "out of range")
  T.errors(function() sb.audio.pattern(1, setmetatable({}, { __len = function() return 9999 end }), 4) end, "too many")
  T.errors(function() sb.audio.arrangement(4, { 5 }) end, "table expected")
  T.errors(function() sb.audio.export("../x", 1) end, "bad file name")
  T.errors(function() sb.audio.export("x", 0) end, "seconds")
  local many = {}
  for i = 1, 65 do many[i] = { bars = 1 } end
  T.errors(function() sb.audio.arrangement(4, many) end, "too many sections")
end)

T.test("instruments, notes, params, samples", function()
  sb.audio.instrument(20, { wave = "sine", wave2 = "saw", wave3 = "off", filter = "bp", lfo_target = "amp",
                            cutoff = { knob = true, value = 900 }, sample = -1 })
  T.ok(sb.audio.note(20, 60))
  T.ok(sb.audio.param(20, "cutoff", 1200))
  T.ok(not sb.audio.param(20, "nope", 1))
  T.ok(sb.audio.pattern(20, { { beat = 0, note = 60 }, { beat = 1 } }, 2, 0))
  sb.audio.mute(20, true)
  local id = sb.audio.load_sample("assets/sounds/rim.wav")
  T.ok(id ~= nil and id >= 0)
  T.eq(sb.audio.load_sample("assets/sounds/nope.wav"), nil)
  T.eq(sb.audio.load_sample("../escape.wav"), nil)
  T.ok(sb.audio.arrangement(4, { { bars = 1, tracks = { 1, 99 } }, { bars = 1 } }))
  sb.audio.clear(20)
  T.frames(2)
end)

T.test("transport and export", function()
  T.near(sb.audio.tempo(), 124, 1e-6)
  T.near(sb.audio.tempo(130), 130, 1e-6)
  sb.audio.play(false)
  local b = sb.audio.beat()
  T.frames(3)
  T.eq(sb.audio.beat(), b)
  sb.audio.play(true)
  sb.audio.master({ gain = 0.7 })
  local path = sb.audio.export("game_test", 0.5)
  T.ok(path and path:find("game_test.wav"))
  main.load_song({ restart = true, immediate = true }) -- restore the song state
end)

T.test("song reload keeps the old song on errors", function()
  local good = main.song_path
  main.song_path = "songs/missing.lua"
  T.frames(1) -- mtime changed: reload attempted and failed
  T.ok(main.song_error:find("cannot read"))
  T.eq(player.song.name, "Ember")
  main.song_path = good
  T.frames(1)
  T.eq(main.song_error, nil)
end)

T.test("replaying a smaller song clears leftover tracks", function()
  local small = assert(require("music.song").compile([[
    instrument "i" { wave = "sine" }
    track "only" { instrument = "i", pattern = "x" }
  ]]))
  player.play(small, { immediate = true })
  T.eq(player.section, nil, "no sections")
  T.frames(1)
  main.load_song({ immediate = true })
  T.eq(#player.song.tracks, 6)
end)

return T.run()
