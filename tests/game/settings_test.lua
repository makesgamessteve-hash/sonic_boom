-- Settings: the menu changes and saves values, they apply to the game and survive a reload;
-- keys remap; subtitles name what you hear; less flashing calms the world.
local T = require("test")
local live = require("game.live")
local menu = require("ui.menu")
local settings = require("game.settings")
local subtitles = require("ui.subtitles")
local input = require("game.input")
local player = require("music.player")
local boom = require("world.boom")
local conductor = require("world.conductor")
local world = require("world.world")
local walker = require("game.player")

local function key(k) return live.event({ type = "key_down", key = k }) end
local function pick(n) key(tostring(n)) end

T.test("O opens settings and each line changes its value", function()
  sb.remove(settings.path)
  settings.load()
  key("O")
  T.eq(live.mode(), "menu")
  T.eq(menu.title, "Settings")
  pick(1) -- volume 100 -> 75
  T.eq(settings.values.volume, 0.75); T.eq(player.volume, 0.75)
  T.eq(menu.sel, 1); T.ok(menu.items[1][1]:find("75%%"))
  pick(2) -- look speed 1 -> 1.5
  T.near(input.mouse_sensitivity, 0.0025 * 1.5, 1e-9)
  pick(3) -- graphics auto -> low
  T.eq(settings.values.quality, 0)
  pick(4); T.ok(boom.reduced and conductor.reduced, "less flashing")
  pick(5); T.ok(subtitles.enabled, "subtitles")
  T.ok(sb.mtime(settings.path) >= 0, "saved")
  key("Escape")
  T.eq(live.mode(), "play")
end)

T.test("saved settings load, broken ones fall back to defaults", function()
  settings.values = nil
  settings.load()
  T.eq(settings.values.volume, 0.75); T.eq(settings.values.quality, 0)
  T.ok(settings.values.subtitles)
  sb.write(settings.path, "return { volume = 'loud', quality = 7, keys = { jump = 'J', nope = 'X' } }")
  settings.load()
  T.eq(settings.values.volume, 1); T.eq(settings.values.quality, nil)
  T.eq(input.bindings.jump[1], "J")
  sb.write(settings.path, "this is not lua")
  settings.load()
  T.eq(input.bindings.jump[1], "Space")
  sb.write(settings.path, "return 5")
  settings.load()
  T.eq(settings.values.look_speed, 1)
  sb.write(settings.path, "return { volume = 0.3 }") -- hand-edited: not one of the steps
  settings.load()
  settings.open()
  pick(1)
  T.eq(settings.values.volume, 1)
  menu.close()
end)

T.test("keys remap, Escape cancels, reset restores", function()
  settings.open()
  pick(6)
  T.eq(menu.title, "Keys  (arrow keys always work too)")
  pick(1) -- forward
  T.eq(settings.waiting, "forward")
  key("I")
  T.eq(input.bindings.forward[1], "I"); T.eq(input.bindings.forward[2], "Up")
  pick(5) -- jump, then cancel
  key("Escape")
  T.eq(input.bindings.jump[1], "Space"); T.eq(menu.title, "Keys  (arrow keys always work too)")
  T.ok(not settings.capture({ type = "key_down", key = "K" }), "nothing waiting")
  key("Up"); key("Return") -- back (the last line)
  T.eq(menu.title, "Settings")
  pick(7) -- reset
  T.eq(input.bindings.forward[1], "W"); T.eq(settings.values.volume, 1)
  key("Escape")
  live.song_menu()
  T.eq(menu.items[#menu.items][1], "Settings")
  menu.close()
end)

T.test("subtitles name loud machines and where they are", function()
  local function m(name, x, z, level) return { track = { name = name }, x = x, z = z, level = level, active = true } end
  local ms = { m("kick", 0, -5, 0.5), m("hat", 5, 0, 0.3), m("bass", -5, 0, 0.2), m("pad", 0, 5, 0.1),
               m("quiet", 0, -5, 0.01), m("bell", 1, -9, 0.09) }
  T.eq(subtitles.caption(ms, 0, 0, 0), "[kick ^] [hat >] [bass <] [pad v]")
  T.eq(subtitles.caption(ms, 0, 0, math.pi / 2), "[kick <] [hat ^] [bass v] [pad >]")
  subtitles.enabled = true
  sb.audio.seek(16)
  T.frames(3)
  T.eq(subtitles.section, "build")
  T.frames(1) -- draws the captions
  subtitles.enabled = false
end)

T.test("less flashing: no shake, small pulses, steady bloom", function()
  boom.reduced, conductor.reduced = true, true
  walker.pos[1], walker.pos[3] = -6, -4
  boom.trigger(-6, 0, -10, 1)
  T.frames(20)
  T.eq(boom.shake, 0)
  for _, mm in ipairs(world.machines) do T.ok(mm.pulse <= 0.3, mm.track.name .. " pulse") end
  boom.reduced, conductor.reduced = false, false
  sb.remove(settings.path)
end)

return T.run()
