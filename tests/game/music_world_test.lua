-- Music drives the world: machines per look, notes, loudness, section moods and the sonic boom.
local T = require("test")
local world = require("world.world")
local machine = require("world.machine")
local conductor = require("world.conductor")
local moods = require("world.moods")
local boom = require("world.boom")
local player = require("music.player")

local function by_name(name)
  for _, m in ipairs(world.machines) do
    if m.track.name == name then return m end
  end
end

local function seek_bar(bar)
  sb.audio.seek(bar * 4)
  T.frames(2)
end

T.test("every track gets the machine of its look", function()
  T.frames(1)
  T.eq(#world.machines, 6)
  for _, m in ipairs(world.machines) do
    T.eq(m.look, require("visuals." .. m.track.look), m.track.name)
    T.ok(#m.parts > 0, m.track.name .. " has parts")
  end
  T.eq(world.look("no_such_look"), require("visuals.default"))
  T.eq(world.look(nil), require("visuals.default"))
end)

T.test("the drop: kicks pulse the furnace and send shockwaves", function()
  seek_bar(8)
  local kick, pad = by_name("kick"), by_name("pad")
  local notes, booms = kick.notes, boom.count
  T.frames(240) -- 4 s = about 8 beats = 2 bars at 124 bpm: 5 kicks
  T.ok(kick.notes >= notes + 4, "kick notes reached the furnace")
  T.ok(boom.count >= booms + 4, "every kick booms")
  T.ok(kick.active, "kick plays in the drop")
  T.ok(not pad.active, "pad rests in the drop")
  T.ok(by_name("bass").level > 0.05, "bass loudness reaches its machine")
  T.eq(player.section.name, "drop")
end)

T.test("sections bring their mood", function()
  seek_bar(17) -- break
  T.frames(240)
  T.near(conductor.env.sun_height, moods["break"].sun_height, 0.05)
  T.eq(conductor.mood_for(nil), moods.day)
  T.eq(conductor.mood_for({ name = "drop", mood = "intro" }), moods.intro)
  T.eq(conductor.mood_for({ name = "unknown" }), moods.day)
end)

T.test("every look reacts to notes", function()
  for _, m in ipairs(world.machines) do
    m.look.note(m, { track = m.track.id, note = 61, vel = 1, beat = 0 })
    m.pulse = 1
    m.look.update(m, 0.016)
  end
  local m = machine.new({ id = 99, name = "x" }, 0, 5, 0)
  m.look = require("visuals.default")
  m.look.build(m)
  m.look.note(m, {})
  m.active = false
  m.look.update(m, 0.016)
  m:free()
  T.eq(#m.parts, 0)
end)

T.test("the shockwave shakes a nearby listener and fades", function()
  boom.clear()
  boom.shake = 0
  boom.trigger(0, 5, 0, 1)
  for _ = 1, 10 do boom.update(1 / 60, 3, 0) end
  T.ok(boom.shake > 0.1, "shake near the ring")
  for _ = 1, 60 do boom.update(1 / 60, 3, 0) end
  T.eq(#boom.waves, 0)
  T.ok(boom.shake < 0.01)
  world.update(0) -- no listener given
end)

T.test("hues and an empty song", function()
  local r, g, b = machine.hue(0)
  T.eq(r, 1); T.eq(g, 0); T.eq(b, 0)
  r, g, b = machine.hue(1 / 3)
  T.near(r, 0, 1e-6); T.near(g, 1, 1e-6); T.near(b, 0, 1e-6)
  local song, sec = player.song, player.section
  player.song, player.section = { sections = {}, beats_per_bar = 4, tracks = {} }, nil
  T.ok(player.plays({}))
  conductor.update(0.016, {})
  player.song, player.section = song, sec
end)

return T.run()
