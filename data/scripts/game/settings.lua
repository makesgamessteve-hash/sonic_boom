-- Player settings: volume, look speed, graphics, accessibility and key bindings. Kept in
-- settings.lua in the user folder; O (or "Settings" in the M menu) opens them.
local menu = require("ui.menu")
local input = require("game.input")
local player = require("music.player")
local boom = require("world.boom")
local conductor = require("world.conductor")
local subtitles = require("ui.subtitles")

local S = {
  path = "settings.lua",
  waiting = nil, -- the action whose key is being remapped
  VOLUMES = { 1, 0.75, 0.5, 0.25, 0 },
  SPEEDS = { 1, 1.5, 2, 0.5, 0.75 },
  QUALITY = { [0] = "low", [1] = "medium", [2] = "high" },
  ACTIONS = { "forward", "back", "left", "right", "jump", "run", "interact" },
}
local base_sensitivity = input.mouse_sensitivity
local default_keys = {}
for _, a in ipairs(S.ACTIONS) do default_keys[a] = input.bindings[a][1] end

local function defaults()
  local keys = {}
  for a, k in pairs(default_keys) do keys[a] = k end
  -- quality nil = whatever the platform picked (touch screens and VR choose lower ones)
  return { volume = 1, look_speed = 1, quality = nil, reduce_flashing = false, subtitles = false, keys = keys }
end
S.values = defaults()

-- Pushes the values into the modules that use them.
function S.apply()
  local v = S.values
  player.set_volume(v.volume)
  input.mouse_sensitivity = base_sensitivity * v.look_speed
  if v.quality then sb.gfx.settings({ quality = v.quality }) end
  boom.reduced, conductor.reduced = v.reduce_flashing, v.reduce_flashing
  subtitles.enabled = v.subtitles
  for a, k in pairs(v.keys) do input.bindings[a][1] = k end
end

local function serialize(v, indent)
  if type(v) ~= "table" then return string.format("%q", v) end
  local keys, out = {}, {}
  for k in pairs(v) do keys[#keys + 1] = k end
  table.sort(keys)
  for _, k in ipairs(keys) do out[#out + 1] = indent .. "  " .. k .. " = " .. serialize(v[k], indent .. "  ") .. "," end
  return "{\n" .. table.concat(out, "\n") .. "\n" .. indent .. "}"
end

function S.save()
  sb.write(S.path, "-- Sonic Boom settings, written by the game.\nreturn " .. serialize(S.values, "") .. "\n")
  S.apply()
end

-- Reads the saved settings; unknown or broken entries keep their defaults.
function S.load()
  S.values = defaults()
  if sb.mtime(S.path) < 0 then return S.apply() end
  local fn = load(sb.read(S.path) or "", "@" .. S.path, "t", {})
  local ok, saved = pcall(fn or error)
  if not ok or type(saved) ~= "table" then
    sb.log("settings: ignoring broken " .. S.path)
    return S.apply()
  end
  local v = S.values
  for _, k in ipairs({ "volume", "look_speed", "reduce_flashing", "subtitles" }) do
    if type(saved[k]) == type(v[k]) then v[k] = saved[k] end
  end
  if S.QUALITY[saved.quality] then v.quality = saved.quality end
  for a in pairs(v.keys) do
    if type(saved.keys) == "table" and type(saved.keys[a]) == "string" then v.keys[a] = saved.keys[a] end
  end
  S.apply()
end

local function next_in(list, v)
  for i, x in ipairs(list) do
    if x == v then return list[i % #list + 1] end
  end
  return list[1]
end

local function on(b) return b and "on" or "off" end

-- Changes one value, saves, and reopens the menu on the same line.
local function change(fn, reopen, line)
  return function()
    fn(S.values)
    S.save()
    reopen()
    menu.sel = line
  end
end

function S.open()
  local v = S.values
  menu.open("Settings", {
    { string.format("Volume         %3d%%", v.volume * 100), change(function(t) t.volume = next_in(S.VOLUMES, t.volume) end, S.open, 1) },
    { string.format("Look speed     %.2gx", v.look_speed), change(function(t) t.look_speed = next_in(S.SPEEDS, t.look_speed) end, S.open, 2) },
    { "Graphics       " .. (S.QUALITY[v.quality] or "auto"), change(function(t) t.quality = ((t.quality or 2) + 1) % 3 end, S.open, 3) },
    { "Less flashing  " .. on(v.reduce_flashing), change(function(t) t.reduce_flashing = not t.reduce_flashing end, S.open, 4) },
    { "Subtitles      " .. on(v.subtitles), change(function(t) t.subtitles = not t.subtitles end, S.open, 5) },
    { "Keys...", S.keys_menu },
    { "Reset to defaults", change(function() S.values = defaults() end, S.open, 7) },
  })
end

function S.keys_menu()
  local items = {}
  for i, a in ipairs(S.ACTIONS) do
    items[i] = { string.format("%-9s %s", a, S.values.keys[a]), function()
      S.waiting = a
      menu.open("Press a key for " .. a .. "  (Escape cancels)", { { "waiting...", S.keys_menu } })
    end }
  end
  items[#items + 1] = { "Back", S.open }
  menu.open("Keys  (arrow keys always work too)", items)
end

-- While a key is being remapped, takes the next key press. Returns true when it used the event.
function S.capture(e)
  if not S.waiting or e.type ~= "key_down" then return false end
  local a = S.waiting
  S.waiting = nil
  if e.key ~= "Escape" then
    S.values.keys[a] = e.key
    S.save()
  end
  S.keys_menu()
  return true
end

return S
