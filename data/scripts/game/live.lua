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

local L = {
  aim = nil,         -- machine under the crosshair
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
  },
}
local main
local error_seen

function L.init(m) main = m end

function L.say(msg)
  L.toast, L.toast_time = msg, 3
  sb.log(msg)
end

function L.mode()
  if editor.is_open then return "edit" end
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

-- The machine nearest the view ray, within 1.5 m of it and L.reach metres away.
function L.pick()
  local dx, dy, dz = sb.gfx.ray()
  local ox, oy, oz = walker.pos[1], walker.pos[2] + walker.eye, walker.pos[3]
  local best, best_t
  for _, m in ipairs(world.machines) do
    local vx, vy, vz = m.x - ox, m.y + 1 - oy, m.z - oz
    local t = vx * dx + vy * dy + vz * dz
    local px, py, pz = vx - dx * t, vy - dy * t, vz - dz * t
    if t > 0 and t < L.reach and px * px + py * py + pz * pz < 2.25 and (not best_t or t < best_t) then
      best, best_t = m, t
    end
  end
  return best
end

function L.knobs()
  local t = L.aim and player.track(L.aim.track.name)
  return t and song.knobs(player.song, t) or {}, t
end

-- Turns the selected knob by steps of 1/50 of its range; the sound changes at once.
function L.turn(steps)
  local list, t = L.knobs()
  local k = list[L.knob]
  if not k then return end
  local v = k.knob.value + steps * (k.knob.max - k.knob.min) / 50
  v = math.max(k.knob.min, math.min(k.knob.max, v))
  k.knob.value = v
  sb.audio.param(t.id, k.param, v)
  L.pending = { knob = k.knob, wait = L.commit_delay }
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
  if sb.modified(main.song_path) then items[#items + 1] = { "Revert to original", L.revert } end
  menu.open("Songs  (* = changed, kept in your user folder)", items)
end

function L.build_menu()
  local items = {}
  for i, p in ipairs(L.palette) do
    items[i] = { p[1] .. " - " .. p[2], function() L.build(i) end }
  end
  menu.open("Build a machine", items)
end

local PLAY_KEYS = {
  Tab = function()
    local line = L.aim and source.track_line(src(), L.aim.track.name)
    sb.input.capture_mouse(false)
    editor.open(main.song_path, line)
  end,
  Q = function() L.knob = L.knob % math.max(1, #L.knobs()) + 1 end,
  B = function() sb.input.capture_mouse(false); L.build_menu() end,
  M = function() sb.input.capture_mouse(false); L.song_menu() end,
}

-- Returns true when the event was used here (main then ignores it).
function L.event(e)
  local mode = L.mode()
  if mode == "edit" then
    if e.type == "text" then editor.insert(e.text) return true end
    if e.type == "key_down" then
      editor.key(e)
      if editor.path == main.song_path and e.ctrl and e.key == "S" then main.load_song() end
    end
    return e.type ~= "mouse_down"
  elseif mode == "menu" then
    if e.type == "key_down" then menu.key(e) end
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
  local aim = L.pick()
  if aim ~= L.aim then L.aim, L.knob = aim, 1 end
  if mode == "play" then
    local wheel = select(4, sb.input.mouse())
    if wheel ~= 0 then L.turn(wheel) end
  end
  if L.pending then
    L.pending.wait = L.pending.wait - dt
    if L.pending.wait <= 0 then L.commit() end
  end
  if main.song_error ~= error_seen then
    error_seen = main.song_error
    world.show_error(error_seen and broken_track(error_seen))
  end
  L.toast_time = math.max(0, L.toast_time - dt)
  if mode == "edit" then
    editor.draw(main.song_error)
  else
    hud.draw(L, main.song_error)
    if mode == "menu" then menu.draw() end
  end
end

return L
