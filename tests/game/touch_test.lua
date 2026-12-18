-- Touch controls: stick, look, tap to pick, knob sliders, on-screen buttons, step grid, menus and
-- the editor, all driven by real (injected) touch events.
local T = require("test")
local live = require("game.live")
local touch = require("game.touch")
local widgets = require("ui.widgets")
local editor = require("ui.editor")
local menu = require("ui.menu")
local grid = require("ui.grid")
local world = require("world.world")
local walker = require("game.player")
local player = require("music.player")

local EMBER = "songs/ember/song.lua"

local function finger(kind, id, x, y, dx, dy)
  sb.input.inject({ type = "touch_" .. kind, id = id, x = x, y = y, dx = dx or 0, dy = dy or 0 })
end

-- Taps pixel (px, py): down and up within one frame.
local function tap_px(px, py)
  local w, h = sb.gfx.screen()
  finger("down", 9, px / w, py / h)
  finger("up", 9, px / w, py / h)
  T.frames(2)
end

local function item(label)
  for _, it in ipairs(widgets.items) do
    if it.label == label then return it end
  end
end

local function press(label)
  local it = assert(item(label), "no button " .. label)
  tap_px(it.x + it.w / 2, it.y + it.h / 2)
end

local function machine(name)
  for _, m in ipairs(world.machines) do
    if m.track.name == name then return m end
  end
end

local function face(name)
  local m = machine(name)
  walker.pos[1], walker.pos[3], walker.yaw, walker.pitch = m.x, m.z + 6, 0, 0
  T.frames(2)
  walker.pos[2], walker.pitch = m.y, -0.1
  T.frames(2)
end

local function reset()
  for _, name in ipairs(sb.list("songs")) do sb.remove("songs/" .. name .. "/song.lua") end
  live.tapped = nil
  live.load(EMBER)
  T.frames(2)
end

T.test("desktop builds have no browser services", function()
  T.eq(sb.web.available, false)
  T.eq(sb.web.touch_screen, false)
  T.eq(sb.web.export_song("ember"), false)
  T.eq(sb.web.import_song(), false)
  T.eq(sb.web.imported(), nil)
  T.eq(sb.web.typed(), nil)
  T.eq(sb.web.keyboard(true), nil)
  -- the browser-only song menu entries, with sb.web stubbed
  local real, calls = sb.web, {}
  sb.web = setmetatable({ available = true,
    export_song = function(name) calls[#calls + 1] = name return true end,
    import_song = function() calls[#calls + 1] = "import" end }, { __index = real })
  live.song_menu()
  local labels = {}
  for i, it in ipairs(menu.items) do labels[it[1]] = i end
  menu.items[labels["Download song (zip)"]][2]()
  menu.items[labels["Import song (zip or lua)"]][2]()
  menu.close()
  sb.web = real
  T.eq(table.concat(calls, ","), "ember,import")
  T.eq(live.toast, "downloading")
end)

T.test("the first touch turns on touch mode and the light graphics tier", function()
  reset()
  T.ok(not touch.active)
  finger("down", 1, 0.8, 0.5)
  T.frames(2)
  T.ok(touch.active)
  T.eq(sb.gfx.stats().height, 180)
  finger("up", 1, 0.8, 0.5)
  T.frames(1)
  T.ok(item("code"), "the button bar is up")
end)

T.test("left stick walks, right drag looks", function()
  reset()
  walker.pos[1], walker.pos[3], walker.yaw, walker.pitch = 0, 20, 0, 0
  finger("down", 2, 0.2, 0.7)
  T.frames(1)
  finger("move", 2, 0.2, 0.5, 0, -0.2)
  T.frames(30)
  T.ok(walker.pos[3] < 18, "walked forward: " .. walker.pos[3])
  finger("cancel", 2, 0.2, 0.5) -- a cancelled finger lets go of the stick
  T.frames(2)
  T.eq(touch.stick, nil)
  T.eq(touch.move(), 0)
  local yaw = walker.yaw
  finger("down", 3, 0.8, 0.5)
  T.frames(1)
  finger("move", 3, 0.9, 0.5, 0.1, 0)
  T.frames(1)
  T.near(walker.yaw, yaw + 0.4, 0.01)
  finger("up", 3, 0.9, 0.5)
  T.frames(1)
  T.eq(touch.look, nil)
  T.eq(touch.turn(), 0)
end)

T.test("tap a machine to select it, then drag its knob slider", function()
  reset()
  face("bass")
  local w, h = sb.gfx.screen()
  tap_px(w / 2, h / 2)
  T.eq(live.tapped, "bass")
  walker.yaw = 2 -- looking away keeps the tapped machine selected
  T.frames(2)
  T.eq(live.aim.track.name, "bass")
  local slider
  for _, it in ipairs(widgets.items) do
    if it.slider and not slider then slider = it end
  end
  finger("down", 4, (slider.x + 1) / w, (slider.y + 1) / h)
  T.frames(1)
  finger("move", 4, (slider.x + slider.w) / w, (slider.y + 1) / h)
  T.frames(2)
  T.near(live.knobs()[1].knob.value, 4000, 1)
  finger("up", 4, (slider.x + slider.w) / w, (slider.y + 1) / h)
  T.frames(60)
  T.ok(sb.read(EMBER):find("knob%(4000, 60, 4000%)"), "slider value written to the source")
  walker.yaw, walker.pitch = 0, 1.4
  T.frames(2)
  tap_px(w / 2, 2) -- the sky: nothing selected
  T.eq(live.tapped, nil)
end)

T.test("step grid toggles steps of a plain pattern", function()
  reset()
  face("kick")
  local w, h = sb.gfx.screen()
  tap_px(w / 2, h / 2)
  press("steps")
  T.ok(not grid.is_open, "kick's pattern is too rich for the grid")
  T.ok(live.toast:find("code editor"))
  face("snare")
  tap_px(w / 2, h / 2)
  T.eq(live.tapped, "snare")
  press("steps")
  T.eq(live.mode(), "grid")
  T.frames(1)
  local first
  for _, it in ipairs(widgets.items) do
    if it.label == "" and not first then first = it end
  end
  tap_px(first.x + 2, first.y + 2)
  T.eq(player.track("snare").pattern, "x x ~ x")
  press("finer")
  T.eq(player.track("snare").pattern, "x ~ x ~ ~ ~ x ~")
  press("finer")
  press("finer")
  T.eq(#grid.steps, 16, "at most 16 steps")
  live.event({ type = "key_down", key = "Escape" })
  T.eq(live.mode(), "play")
  T.frames(1)
  press("steps")
  press("done")
  T.eq(live.mode(), "play")
end)

T.test("buttons open build, songs and code; taps pick menu items and place the cursor", function()
  reset()
  walker.pos[1], walker.pos[3], walker.yaw, walker.pitch = 0, 20, 0, 0
  press("build")
  T.eq(live.mode(), "menu")
  T.frames(1)
  local l = menu.layout
  tap_px(l.x + l.w / 2, l.y + 2 * l.lh) -- item 1
  T.ok(machine("furnace1"), "built by tap")
  press("songs")
  T.frames(1)
  tap_px(1, 1) -- outside the panel
  T.eq(live.mode(), "play")
  press("songs")
  press("close")
  T.eq(live.mode(), "play")
  press("code")
  T.eq(live.mode(), "edit")
  T.frames(1)
  local e = editor.layout
  tap_px(e.x + 3.5 * e.ch, e.y + 2.5 * e.lh) -- the middle of a character cell
  T.eq(editor.row, editor.top + 2)
  T.eq(editor.col, 4)
  editor.type("ab\bc\n")
  T.eq(editor.lines[editor.row - 1]:sub(4, 5), "ac")
  editor.type("\b")
  editor.type(nil)
  press("undo")
  press("pg dn")
  press("pg up")
  press("keys")
  press("save")
  T.ok(sb.modified(EMBER))
  press("close")
  T.eq(live.mode(), "play")
  live.event({ type = "mouse_down", button = 1 })
  T.frames(1)
end)

return T.run()
