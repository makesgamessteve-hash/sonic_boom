-- Live coding in the world: aim at a machine and turn its knobs, open its code (Tab), build new
-- machines (B) and manage songs (M). Every change is written to the song source, which hot-reloads.
local song = require("music.song")
local source = require("music.source")
local player = require("music.player")
local world = require("world.world")
local walker = require("game.player")
local editor = require("ui.editor")
local menu = require("ui.menu")
local hud = require("ui.hud")
local grid = require("ui.grid")
local widgets = require("ui.widgets")
local touch = require("game.touch")
local settings = require("game.settings")
local subtitles = require("ui.subtitles")

local L = {
  aim = nil,         -- machine under the crosshair, or the one tapped on a touch screen
  tapped = nil,      -- name of the track whose machine was tapped
  touch = touch,
  knob = 1,          -- selected knob of the aimed machine
  pending = nil,     -- { knob, value, wait } waiting to be written to the source
  commit_delay = 0.6, -- seconds a knob must rest before its value is written to the source
  toast = nil, toast_time = 0,
  reach = 15,        -- metres
  -- B palette: look, preset, pattern, octave
  palette = {
    { "furnace", "kick", "x ~ x ~" },
    { "bellows", "clap", "~ x ~ x" },
    { "spire", "hat", "[~ x]*4" },
    { "pool", "bass", "d ~ d f", 2 },
    { "fog", "pad", "<d,f,a> _ _ _", 3 },
    { "crystal", "pluck", "d4 f4 a4 c5" },
    { "drum", "tom", "x ~ [x x] ~" },
    { "gong", "gong", "x ~ ~ ~ | ~ ~ ~ ~" },
    { "lantern", "vox", "c4 ~ eb4 ~ | g4 ~ ~ ~" },
  },
}
local main
local error_seen

function L.init(m)
  main = m
  if sb.web.touch_screen then touch.enable() end
  settings.load()
end

function L.say(msg)
  L.toast, L.toast_time = msg, 3
  sb.log(msg)
end

function L.mode()
  if editor.is_open then return "edit" end
  if grid.is_open then return "grid" end
  if menu.is_open then return "menu" end
  return "play"
end

local function src() return sb.read(main.song_path) or "" end

-- Writes new song text (nil means the edit could not be made) and reloads it right away.
local function write(text, what)
  if not text then return L.say("cannot " .. what) end
  local ok, err = sb.write(main.song_path, text)
  if not ok then return L.say(err) end
  main.load_song()
  return true
end

-- The machine nearest the view ray through pixel (x, y) (default: the centre), within 1.5 m of the
-- ray and L.reach metres away.
function L.pick(x, y)
  local dx, dy, dz = sb.gfx.ray(x, y)
  return L.pick_ray(walker.pos[1], walker.pos[2] + walker.eye, walker.pos[3], dx, dy, dz)
end

-- The machine nearest the ray from (ox, oy, oz) along the unit vector (dx, dy, dz), and its distance.
function L.pick_ray(ox, oy, oz, dx, dy, dz)
  local best, best_t
  for _, m in ipairs(world.machines) do
    local vx, vy, vz = m.x - ox, m.y + 1 - oy, m.z - oz
    local t = vx * dx + vy * dy + vz * dz
    local px, py, pz = vx - dx * t, vy - dy * t, vz - dz * t
    if t > 0 and t < L.reach and px * px + py * py + pz * pz < 2.25 and (not best_t or t < best_t) then
      best, best_t = m, t
    end
  end
  return best, best_t
end

function L.knobs()
  local t = L.aim and player.track(L.aim.track.name)
  return t and song.knobs(player.song, t) or {}, t
end

-- Sets knob i of the aimed machine (clamped to its range); the sound changes at once.
function L.set(i, v)
  local list, t = L.knobs()
  local k = list[i]
  if not k then return end
  L.knob = i
  v = math.max(k.knob.min, math.min(k.knob.max, v))
  k.knob.value = v
  sb.audio.param(t.id, k.param, v)
  L.pending = { knob = k.knob, wait = L.commit_delay }
end

-- Turns the selected knob by steps of 1/50 of its range.
function L.turn(steps)
  local k = L.knobs()[L.knob]
  if k then L.set(L.knob, k.knob.value + steps * (k.knob.max - k.knob.min) / 50) end
end

function L.commit()
  local k = L.pending.knob
  L.pending = nil
  write(source.set_knob(src(), k.line, k.nth, k.value), "find that knob in the source")
end

local function unique(base)
  local n = 1
  while player.track(base .. n) do n = n + 1 end
  return base .. n
end

-- Places a palette machine 4 m in front of the player.
function L.build(i)
  local look, preset, pattern, octave = table.unpack(L.palette[i])
  local x = walker.pos[1] + math.sin(walker.yaw) * 4
  local z = walker.pos[3] - math.cos(walker.yaw) * 4
  local name = unique(look)
  if write(source.add_track(src(), { name = name, preset = preset, pattern = pattern, octave = octave,
      at = { math.floor(x * 2 + 0.5) / 2, 0, math.floor(z * 2 + 0.5) / 2 }, look = look }), "add a machine") then
    L.say("built " .. name .. " - Tab to edit its pattern")
  end
end

function L.add_section()
  local name = "part" .. (#player.song.sections + 1)
  if write(source.add_section(src(), name, 4), "find the sections list") then L.say("added section " .. name) end
end

-- Song folders under songs/ that hold a song.lua.
function L.songs()
  local out = {}
  for _, name in ipairs(sb.list("songs")) do
    if sb.mtime("songs/" .. name .. "/song.lua") >= 0 then out[#out + 1] = name end
  end
  return out
end

local function free_name()
  local taken = {}
  for _, n in ipairs(L.songs()) do taken[n] = true end
  local i = 1
  while taken["song-" .. i] do i = i + 1 end
  return "song-" .. i
end

function L.load(path)
  main.song_path = path
  main.load_song({ restart = true, immediate = true })
  L.say("playing " .. path)
end

-- Saves text as a new song folder and switches to it.
function L.new_song(text)
  local name = free_name()
  local path = "songs/" .. name .. "/song.lua"
  local ok, err = sb.write(path, text or source.template(name))
  if not ok then return L.say(err) end
  L.load(path)
end

function L.revert()
  sb.remove(main.song_path)
  if sb.mtime(main.song_path) < 0 then main.song_path = "songs/ember/song.lua" end
  L.load(main.song_path)
end

-- Renders the whole arrangement to a WAV in the exports folder, then resumes where it was.
function L.export()
  local s = player.song
  local beats = 0
  for _, sec in ipairs(s.sections) do beats = beats + sec.bars * s.beats_per_bar end
  local beat = sb.audio.beat()
  sb.audio.seek(0)
  local path = sb.audio.export(main.song_path:match("([^/]+)/song%.lua$") or "song",
    math.min(600, beats * 60 / s.bpm))
  sb.audio.seek(beat)
  L.say(path and ("exported " .. path) or "export failed")
end

function L.song_menu()
  local items = {}
  for _, name in ipairs(L.songs()) do
    local path = "songs/" .. name .. "/song.lua"
    local mark = (path == main.song_path and "> " or "  ") .. name .. (sb.modified(path) and " *" or "")
    items[#items + 1] = { mark, function() L.load(path) end }
  end
  items[#items + 1] = { "New song", function() L.new_song() end }
  items[#items + 1] = { "Save as copy", function() L.new_song(src()) end }
  items[#items + 1] = { "Add section", L.add_section }
  items[#items + 1] = { "Export WAV", L.export }
  if sb.web.available then
    items[#items + 1] = { "Download song (zip)", function()
      L.say(sb.web.export_song(main.song_path:match("songs/([^/]+)/")) and "downloading" or "cannot export")
    end }
    items[#items + 1] = { "Import song (zip or lua)", function() sb.web.import_song() end }
  end
  if sb.modified(main.song_path) then items[#items + 1] = { "Revert to original", L.revert } end
  items[#items + 1] = { "Settings", settings.open }
  menu.open("Songs  (* = changed, kept in your user folder)", items)
end

function L.build_menu()
  local items = {}
  for i, p in ipairs(L.palette) do
    items[i] = { p[1] .. " - " .. p[2], function() L.build(i) end }
  end
  menu.open("Build a machine", items)
end

function L.code()
  local line = L.aim and source.track_line(src(), L.aim.track.name)
  sb.input.capture_mouse(false)
  editor.open(main.song_path, line)
  if touch.active then sb.web.keyboard(true) end
end

local function close_editor()
  editor.close()
  sb.web.keyboard(false)
end

-- Opens the step grid for the aimed track.
function L.steps()
  local t = L.aim and player.track(L.aim.track.name)
  if t and not grid.open(t.name, t.pattern) then L.say("this pattern needs the code editor") end
end

local function set_pattern(p)
  write(source.set_pattern(src(), grid.name, p), "find that pattern")
end

-- On-screen buttons for touch screens, per mode.
local BAR = {
  play = { { "code", function() L.code() end }, { "steps", function() L.steps() end },
           { "build", function() L.build_menu() end }, { "songs", function() L.song_menu() end },
           { "settings", function() settings.open() end } },
  edit = { { "save", function() editor.save(); main.load_song() end }, { "undo", function() editor.key({ key = "Z", ctrl = true }) end },
           { "keys", function() sb.web.keyboard(true) end }, { "pg up", function() editor.key({ key = "PageUp" }) end },
           { "pg dn", function() editor.key({ key = "PageDown" }) end }, { "close", close_editor } },
  menu = { { "close", function() menu.close() end } },
  grid = {},
}

local function draw_bar(mode)
  local w, h = sb.gfx.screen()
  local s = widgets.scale()
  local items = BAR[mode]
  local bw, bh = math.min(96 * s, w / math.max(1, #items)), 28 * s
  for i, b in ipairs(items) do
    widgets.button((i - 1) * bw + s, h - bh - s, bw - 2 * s, bh, b[1], b[2])
  end
end

-- A tap that hit no button: picks a machine in play, moves the cursor in the editor, picks a menu item.
function L.tap(px, py, mode)
  if mode == "play" then
    local m = L.pick(px, py)
    L.tapped = m and m.track.name
  elseif mode == "edit" then
    editor.tap(px, py)
  elseif mode == "menu" then
    menu.tap(px, py)
  end
end

local PLAY_KEYS = {
  Tab = L.code,
  Q = function() L.knob = L.knob % math.max(1, #L.knobs()) + 1 end,
  B = function() sb.input.capture_mouse(false); L.build_menu() end,
  M = function() sb.input.capture_mouse(false); L.song_menu() end,
  O = function() sb.input.capture_mouse(false); settings.open() end,
}

-- Returns true when the event was used here (main then ignores it).
function L.event(e)
  local mode = L.mode()
  local used, tx, ty = touch.event(e, mode == "play")
  if tx then L.tap(tx, ty, mode) end
  if used then return true end
  if mode == "edit" then
    if e.type == "text" then editor.insert(e.text) return true end
    if e.type == "key_down" then
      if e.key == "Escape" then close_editor() else editor.key(e) end
      if editor.path == main.song_path and e.ctrl and e.key == "S" then main.load_song() end
    end
    return e.type ~= "mouse_down"
  elseif mode == "menu" then
    if e.type == "key_down" and not settings.capture(e) then menu.key(e) end
    return true
  elseif mode == "grid" then
    if e.type == "key_down" and e.key == "Escape" then grid.close() end
    return true
  end
  if e.type == "key_down" and PLAY_KEYS[e.key] and not e.rep then
    PLAY_KEYS[e.key]()
    return true
  end
  if e.type == "pad_down" and (e.button == "dpup" or e.button == "dpdown") then
    L.turn(e.button == "dpup" and 1 or -1)
    return true
  end
  return false
end

-- The machine of the track a song error points at: by source line, else by name in the message.
local function broken_track(err)
  local line = source.error_line(err)
  return line and source.track_at(src(), line) or err:match("track '(.-)'")
end

function L.update(dt)
  local mode = L.mode()
  walker.frozen = mode ~= "play"
  touch.update()
  local aim = L.pick()
  if L.tapped then -- a tapped machine stays selected until another tap
    aim = nil
    for _, m in ipairs(world.machines) do
      if m.track.name == L.tapped then aim = m end
    end
  end
  if aim ~= L.aim then L.aim, L.knob = aim, 1 end
  if mode == "play" then
    local wheel = select(4, sb.input.mouse())
    if wheel ~= 0 then L.turn(wheel) end
  end
  if L.pending then
    L.pending.wait = L.pending.wait - dt
    if L.pending.wait <= 0 then L.commit() end
  end
  local name = sb.web.imported()
  if name then L.load("songs/" .. name .. "/song.lua") end
  if mode == "edit" then
    editor.type(sb.web.typed())
  end
  if main.song_error ~= error_seen then
    error_seen = main.song_error
    world.show_error(error_seen and broken_track(error_seen))
  end
  L.toast_time = math.max(0, L.toast_time - dt)
  if mode == "edit" then
    editor.draw(main.song_error)
  else
    if mode == "grid" then grid.draw(set_pattern) else hud.draw(L, main.song_error) end
    subtitles.draw(world.machines, walker.pos[1], walker.pos[3], walker.yaw, dt)
    if mode == "menu" then menu.draw() end
  end
  if touch.active then
    draw_bar(mode)
    touch.draw()
  end
  widgets.frame()
end

return L
