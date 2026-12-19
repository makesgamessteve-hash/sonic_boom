-- Live coding in game: knobs write the source, the editor saves and reloads, machines get built,
-- songs are created, saved, reverted and exported, and errors show on the broken machine.
local T = require("test")
local main = require("main")
local live = require("game.live")
local editor = require("ui.editor")
local menu = require("ui.menu")
local world = require("world.world")
local walker = require("game.player")
local player = require("music.player")
local source = require("music.source")

local EMBER = "songs/ember/song.lua"

local function reset()
  for _, name in ipairs(sb.list("songs")) do sb.remove("songs/" .. name .. "/song.lua") end
  if editor.is_open then editor.close() end
  menu.close()
  live.load(EMBER)
  T.frames(1)
end

local function key(k, mods)
  local e = { type = "key_down", key = k }
  for m, v in pairs(mods or {}) do e[m] = v end
  return live.event(e)
end

local function machine(name)
  for _, m in ipairs(world.machines) do
    if m.track.name == name then return m end
  end
end

-- Stands 6 m south of a machine, looking straight at it.
local function face(name)
  local m = machine(name)
  walker.pos[1], walker.pos[3] = m.x, m.z + 6
  walker.yaw, walker.pitch = 0, 0
  T.frames(2)
  walker.pos[2] = m.y -- the machine centre (1 m up) sits just below eye height
  walker.pitch = -0.1
  T.frames(2)
end

T.test("aim at a machine and turn its knob: sound now, source after a pause", function()
  reset()
  face("bass")
  T.eq(live.aim and live.aim.track.name, "bass")
  local list = live.knobs()
  T.eq(#list, 2)
  T.eq(list[1].param, "cutoff")
  key("Q")
  T.eq(live.knob, 2)
  key("Q")
  T.eq(live.knob, 1)
  live.turn(5) -- (4000 - 60) / 50 * 5 = 394 Hz up
  T.near(list[1].knob.value, 774, 0.01)
  T.ok(live.pending)
  T.frames(60)
  T.ok(not live.pending, "committed after the pause")
  T.ok(sb.modified(EMBER), "a user copy was written")
  T.ok(sb.read(EMBER):find("knob%(774, 60, 4000%)"), "the literal changed")
  T.eq(live.knobs()[1].knob.value, 774, "the reloaded song has the new value")
  live.turn(-1000)
  T.eq(live.knobs()[1].knob.value, 60, "clamped at the minimum")
  live.event({ type = "pad_down", button = "dpup" })
  T.ok(live.knobs()[1].knob.value > 60)
  T.frames(60)
  local queued = sb.gfx.stats().overlay
  T.eq(sb.gfx.text(0, 0, "a\u{2014}b c", 2), 80, "16 px per character, UTF-8 counts once")
  sb.gfx.rect(0, 0, 4, 4)
  T.eq(sb.gfx.stats().overlay, queued + 5, "4 glyphs (spaces are free) and a rect queued")
end)

T.test("Tab opens the aimed track's code; typing, undo, save reloads the song", function()
  reset()
  face("hat")
  key("Tab")
  T.eq(live.mode(), "edit")
  T.frames(1)
  T.ok(walker.frozen)
  T.eq(editor.row, source.track_line(sb.read(EMBER), "hat"))
  editor.key({ key = "Home" })
  live.event({ type = "text", text = "-- hi\n" })
  T.ok(editor.dirty)
  editor.key({ key = "Z", ctrl = true })
  T.ok(not editor.text():find("%-%- hi"))
  editor.key({ key = "Y", ctrl = true })
  T.ok(editor.text():find("%-%- hi"))
  T.ok(not live.event({ type = "mouse_down", button = 1 }), "clicks pass through")
  T.frames(2)
  key("S", { ctrl = true })
  T.ok(sb.read(EMBER):find("%-%- hi"))
  T.eq(main.song_error, nil)
  key("Escape")
  T.eq(live.mode(), "play")
  T.frames(1)
  T.ok(not walker.frozen)
end)

T.test("editor keys move, delete and join lines", function()
  reset()
  editor.open(EMBER, 2)
  local function k(name) editor.key({ key = name }) end
  local n = #editor.lines
  k("End"); k("Right"); T.eq(editor.row, 3); T.eq(editor.col, 1)
  k("Left"); T.eq(editor.row, 2)
  k("Left"); k("Right"); k("Home"); k("Left"); T.eq(editor.row, 1)
  k("Down"); k("PageDown"); k("PageUp"); k("Up"); T.eq(editor.row, 1)
  editor.row, editor.col = 2, 1
  k("Backspace"); T.eq(#editor.lines, n - 1, "joined with the line above")
  k("Delete"); k("End"); k("Delete"); T.eq(#editor.lines, n - 2, "joined with the line below")
  k("Home"); k("Right"); k("Backspace")
  k("Tab"); k("Return"); T.eq(#editor.lines, n - 1)
  editor.row, editor.col = #editor.lines, 1
  editor.lines[editor.row] = ""
  k("Delete"); k("Backspace")
  editor.row = 1
  k("Backspace")
  editor.top = 50
  T.frames(35) -- draws (cursor blinking) with the cursor scrolled back into view
  T.eq(editor.top, editor.row)
  k("Escape")
end)

T.test("a broken save shows the error and marks the broken machine", function()
  reset()
  local src = sb.read(EMBER)
  local line = source.track_line(src, "snare")
  local lines = source.lines(src)
  lines[line + 1] = lines[line + 1]:gsub('pattern = "', 'pattern = "x [')
  sb.write(EMBER, source.join(lines))
  T.frames(3)
  T.ok(main.song_error, "error kept")
  T.eq(world.error_track, "snare")
  T.ok(#world.error_fx == 2)
  T.eq(player.track("snare").pattern, "~ x ~ x", "the old song keeps playing")
  editor.open(EMBER)
  T.frames(2) -- the editor draws the error line
  editor.close()
  sb.remove(EMBER)
  T.frames(3)
  T.eq(main.song_error, nil)
  T.eq(world.error_track, nil)
end)

T.test("B builds a machine in front of the player", function()
  reset()
  walker.pos[1], walker.pos[3], walker.yaw = 0, 20, 0
  key("B")
  T.eq(live.mode(), "menu")
  T.frames(2)
  key("Down")
  key("Up")
  key("Up")
  T.eq(menu.sel, #live.palette)
  key("Return")
  T.eq(live.mode(), "play")
  local m = machine("lantern1")
  T.ok(m, "lantern1 built")
  T.near(m.z, 16, 0.6)
  T.eq(player.track("lantern1").instrument, "lantern1")
  key("B")
  key("1")
  T.ok(machine("furnace1"))
  key("B")
  key("Escape")
  T.eq(live.mode(), "play")
end)

T.test("M: add section, new song, save as copy, load, export, revert", function()
  reset()
  local sections = #player.song.sections
  live.song_menu()
  T.frames(1)
  for i, item in ipairs(menu.items) do
    if item[1] == "Add section" then key(tostring(i)) end
  end
  T.eq(#player.song.sections, sections + 1)
  T.eq(player.song.sections[sections + 1].name, "part" .. (sections + 1))
  live.new_song()
  T.eq(main.song_path, "songs/song-1/song.lua")
  T.eq(#player.song.tracks, 1)
  live.new_song(sb.read(EMBER))
  T.eq(main.song_path, "songs/song-2/song.lua")
  T.eq(player.song.name, "Ember")
  live.song_menu()
  T.eq(menu.items[1][1]:sub(1, 2), "  ")
  local labels = {}
  for _, item in ipairs(menu.items) do labels[#labels + 1] = item[1] end
  T.ok(table.concat(labels, "|"):find("> song%-2 %*"), "current song is marked")
  menu.close()
  live.export()
  T.ok(live.toast:find("exported"), live.toast)
  live.load(EMBER)
  T.ok(sb.modified(EMBER))
  live.revert()
  T.ok(not sb.modified(EMBER))
  T.eq(#player.song.sections, sections)
  live.load("songs/song-1/song.lua")
  live.revert() -- a song with no original falls back to Ember
  T.eq(main.song_path, EMBER)
end)

T.test("edits that cannot be made say so", function()
  reset()
  live.pending = { knob = { line = 1, nth = 1, value = 3 }, wait = 0 }
  T.frames(1)
  T.ok(live.toast:find("cannot"), live.toast)
  sb.write(EMBER, 'song { name = "x", bpm = 100 }\n')
  T.frames(2)
  live.add_section()
  T.ok(live.toast:find("cannot find the sections"), live.toast)
  reset()
end)

return T.run()
