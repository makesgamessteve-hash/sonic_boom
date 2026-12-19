-- Shipped content: every song loads, builds a machine per track, plays every track and stays at
-- a sane loudness; samples and voxel model files load.
local T = require("test")
local main = require("main")
local live = require("game.live")
local world = require("world.world")
local player = require("music.player")
local song = require("music.song")

local SONGS = { "ember", "tutorial", "tidepool", "foundry", "lanterns" }

for _, name in ipairs(SONGS) do
  T.test("song " .. name .. " plays every track", function()
    live.load("songs/" .. name .. "/song.lua")
    T.eq(main.song_error, nil)
    local s = player.song
    T.eq(#world.machines, #s.tracks)
    local heard, loudest, beat = {}, 0, 0
    local cursor, events = 0, nil
    repeat events, cursor = sb.audio.events(cursor) until #events == 0 -- skip older notes
    for _, sec in ipairs(s.sections) do
      sb.audio.seek(beat)
      T.frames(1) -- the synth takes the seek on its next block
      while sb.audio.beat() < beat + s.beats_per_bar + 0.5 do -- one bar of each section
        T.frames(10)
        loudest = math.max(loudest, sb.audio.analysis().rms)
        events, cursor = sb.audio.events(cursor)
        for _, ev in ipairs(events) do heard[ev.track] = true end
      end
      beat = beat + sec.bars * s.beats_per_bar
    end
    for _, t in ipairs(s.tracks) do T.ok(heard[t.id], t.name .. " was heard") end
    T.ok(loudest > 0.2 and loudest < 0.9, "loudness " .. loudest) -- ember peaks near 0.65
  end)
end

T.test("bad sample paths are song errors", function()
  local s, err = song.compile('instrument "x" (preset("sampler", { sample = "assets/sounds/none.wav" }))')
  T.eq(s, nil)
  T.eq(err, "instrument 'x': cannot load sample 'assets/sounds/none.wav'")
  T.ok(song.compile('instrument "t" (preset("tom"))'), "a sample preset compiles")
end)

T.test("every palette look builds", function()
  live.load("songs/tutorial/song.lua")
  for i = 1, #live.palette do live.build(i) end
  T.eq(main.song_error, nil)
  T.eq(#world.machines, 4 + #live.palette)
  T.frames(30)
  sb.remove("songs/tutorial/song.lua")
  live.load("songs/ember/song.lua")
end)

return T.run()
