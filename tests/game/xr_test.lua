-- VR with a pretend headset (sb.test.xr): stereo rendering, the overlay panel, walking and snap
-- turning, the laser selecting machines and pressing panel buttons, knob grabbing, the keyboard.
local T = require("test")
local xr = require("game.xr")
local live = require("game.live")
local menu = require("ui.menu")
local editor = require("ui.editor")
local widgets = require("ui.widgets")
local walker = require("game.player")
local world = require("world.world")

local EMBER = "songs/ember/song.lua"
local HAND = { 0.2, 1.3, -0.1 } -- right hand position in the reference space

local state = { head = { x = 0, y = 1.6, z = 0 }, hands = {} }
local function headset() sb.test.xr(state) end

local function machine(name)
  for _, m in ipairs(world.machines) do
    if m.track.name == name then return m end
  end
end

-- Points the right hand at a world position (the rig has yaw 0, so reference = world - feet).
local function aim(target, extra)
  local o = { HAND[1] + walker.pos[1], HAND[2] + walker.pos[2], HAND[3] + walker.pos[3] }
  local d = { target[1] - o[1], target[2] - o[2], target[3] - o[3] }
  local len = math.sqrt(d[1] ^ 2 + d[2] ^ 2 + d[3] ^ 2)
  local h = { x = HAND[1], y = HAND[2], z = HAND[3], yaw = math.atan(d[1], -d[3]), pitch = math.asin(d[2] / len) }
  for k, v in pairs(extra or {}) do h[k] = v end
  state.hands[2] = h
  headset()
end

local function item(label)
  for _, it in ipairs(widgets.items) do
    if it.label == label then return it end
  end
end

-- Points at a panel button and clicks it with the trigger.
local function click(label)
  local it = assert(item(label), "no button " .. label)
  aim(xr.point(it.x + it.w / 2, it.y + it.h / 2))
  T.frames(1)
  aim(xr.point(it.x + it.w / 2, it.y + it.h / 2), { trigger = 1 })
  T.frames(1)
  state.hands[2].trigger = 0
  headset()
  T.frames(1)
end

local function stand(x, z)
  walker.pos[1], walker.pos[2], walker.pos[3], walker.yaw = x, world.ground(x, z), z, 0
  T.frames(2)
end

T.test("a headset renders both eyes and shows the overlay on a panel", function()
  for _, name in ipairs(sb.list("songs")) do sb.remove("songs/" .. name .. "/song.lua") end
  stand(0, 20)
  headset()
  T.frames(3)
  local s = sb.gfx.stats()
  T.eq(s.eyes, 2)
  T.ok(s.panel, "panel drawn")
  T.eq(s.height, 240)
  T.eq(select(2, sb.gfx.screen()), 540, "UI lays out on the panel")
  T.ok(xr.on)
  local x, y, z, yaw = sb.xr.head()
  T.near(y, walker.pos[2] + 1.6, 0.01)
  T.near(yaw, 0, 0.01)
  T.eq(sb.xr.hand(1), nil)
  T.errors(function() sb.xr.hand(3) end, "hand is 1")
end)

T.test("left stick walks where you look, right stick turns in steps", function()
  stand(0, 20)
  state.hands = { { x = -0.2, y = 1.2, z = -0.2, stick_y = -1 } }
  headset()
  T.frames(30)
  T.ok(walker.pos[3] < 18, "walked forward: " .. walker.pos[3])
  state.hands = { nil, { x = 0.2, y = 1.2, z = -0.2, stick_x = 1 } }
  headset()
  T.frames(5)
  T.near(walker.yaw, math.rad(30), 0.001, "one step per flick")
  state.hands[2].stick_x = 0
  headset()
  T.frames(1)
  state.hands[2].stick_x = -1
  headset()
  T.frames(1)
  T.near(walker.yaw, 0, 0.001)
  state.hands = {}
  headset()
  T.frames(1)
end)

T.test("the laser selects a machine; squeeze and twist turns its knob", function()
  local m = machine("bass")
  stand(m.x, m.z + 6)
  local centre = { m.x, m.y + 1, m.z }
  aim(centre)
  T.frames(1)
  aim(centre, { trigger = 1 })
  T.frames(1)
  T.eq(live.tapped, "bass")
  aim(centre, { squeeze = 1 })
  T.frames(1)
  local k = live.knobs()[1].knob
  local before = k.value
  aim(centre, { squeeze = 1, roll = -0.5 })
  T.frames(1)
  T.near(k.value, before + 0.5 / math.pi * (k.max - k.min), 1)
  aim(centre, { a = 1 })
  T.frames(1)
  T.eq(live.knob, 2, "A picks the next knob")
  aim(centre)
  T.frames(60)
  T.ok(sb.modified(EMBER), "twisted value written to the source")
  aim({ m.x, m.y + 40, m.z - 20 }, { trigger = 1 }) -- the sky
  T.frames(1)
  T.eq(live.tapped, nil)
  aim(centre)
  T.frames(1)
end)

T.test("knob sliders on the wrist panel follow the laser", function()
  local m = machine("bass")
  stand(m.x, m.z + 6)
  state.hands[1] = { x = -0.2, y = 1.1, z = -0.3 }
  aim({ m.x, m.y + 1, m.z }, { trigger = 1 })
  T.frames(1)
  aim({ m.x, m.y + 1, m.z })
  T.frames(2)
  local slider
  for _, it in ipairs(widgets.items) do
    if it.slider and not slider then slider = it end
  end
  local y = slider.y + slider.h / 2
  aim(xr.point(slider.x + 2, y))
  T.frames(1)
  aim(xr.point(slider.x + 2, y), { trigger = 1 })
  T.frames(1)
  aim(xr.point(slider.x + slider.w - 1, y), { trigger = 1 })
  T.frames(1)
  local k = live.knobs()[1].knob
  T.ok(k.value > k.max * 0.9, "dragged to the top: " .. k.value)
  aim(xr.point(slider.x + 2, y))
  T.frames(1)
  state.hands[1] = nil
end)

T.test("panel buttons, menus and the code keyboard work by laser", function()
  stand(0, 20)
  state.hands = {}
  aim({ 0, 0, 0 })
  T.frames(2)
  click("songs")
  T.eq(live.mode(), "menu")
  T.frames(1)
  local l, new = menu.layout, 1
  while menu.items[new][1] ~= "New song" do new = new + 1 end
  aim(xr.point(l.x + l.w / 2, l.y + (new + 1) * l.lh))
  T.frames(1)
  aim(xr.point(l.x + l.w / 2, l.y + (new + 1) * l.lh), { trigger = 1 })
  T.frames(2)
  T.eq(require("main").song_path, "songs/song-1/song.lua")
  live.load(EMBER)
  state.hands[1] = { x = -0.2, y = 1.1, z = -0.3, a = 1 } -- X: build
  aim({ 0, 0, 0 })
  T.frames(1)
  T.eq(live.mode(), "menu")
  state.hands[1].a = 0
  aim({ 0, 0, 0 })
  T.frames(1)
  state.hands[1].a = 1
  aim({ 0, 0, 0 })
  T.frames(1)
  T.eq(live.mode(), "play", "X again closes it")
  state.hands[1] = { x = -0.2, y = 1.1, z = -0.3, b = 1 } -- Y: songs
  aim({ 0, 0, 0 })
  T.frames(1)
  T.eq(live.mode(), "menu")
  aim({ 0, 40, -20 }, { trigger = 1 }) -- pointing away closes a menu
  T.frames(1)
  T.eq(live.mode(), "play")
  for _, b in ipairs({ 0, 1, 0, 1 }) do -- Y opens the songs, Y again closes them
    state.hands[1].b = b
    aim({ 0, 0, 0 })
    T.frames(1)
    if b == 1 then T.eq(live.mode(), _ == 2 and "menu" or "play") end
  end
  state.hands[1] = nil

  aim({ 0, 0, 0 }, { b = 1 }) -- B: code
  T.frames(2)
  T.eq(live.mode(), "edit")
  T.ok(editor.reserve > 0, "room kept for the keyboard")
  local line = editor.lines[editor.row]
  click("q")
  click("shift")
  click("W")
  click("shift")
  click("space")
  click("del")
  click("enter")
  T.eq(editor.lines[editor.row - 1], line:sub(1, editor.col - 1) .. "qW" .. "", "typed by laser")
  local spot = xr.point(10, 300)
  aim(spot)
  T.frames(1)
  aim(spot, { trigger = 1 }) -- a tap in the text moves the cursor
  T.frames(1)
  aim({ 0, 0, 0 })
  T.frames(1)
  aim({ 0, 0, 0 }, { b = 1 })
  T.frames(1)
  T.eq(live.mode(), "play", "B closes the code")
end)

T.test("ending the session goes back to the window", function()
  sb.test.xr(nil)
  T.frames(2)
  T.ok(not xr.on)
  T.eq(sb.gfx.stats().eyes, 1)
  T.ok(not sb.gfx.stats().panel)
  T.eq(sb.xr.active(), false)
end)

return T.run()
