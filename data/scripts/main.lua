-- Entry point. The engine calls these functions; everything else is up to the scripts.
local hot = require("lib.hot")
local song = require("music.song")
local player = require("music.player")
local world = require("world.world")
local walker = require("game.player")
local live = require("game.live")
local xr = require("game.xr")

local M = { song_path = "songs/ember/song.lua", song_error = nil }
local song_mtime

-- (Re)loads the current song; a broken edit keeps the old song playing.
function M.load_song(opts)
  song_mtime = sb.mtime(M.song_path)
  local s, err = song.load(M.song_path)
  M.song_error = err
  if not s then
    sb.log("song error: " .. err)
    return false
  end
  player.play(s, opts)
  if world.grid then world.place_machines(s) end
  return true
end

function M.init()
  sb.log("Sonic Boom " .. sb.version .. " started on " .. sb.platform())
  M.load_song({ restart = true, immediate = true })
  world.build(player.song)
  live.init(M)
end

function M.update(dt)
  hot.update(dt)
  if sb.mtime(M.song_path) ~= song_mtime then M.load_song() end
  player.update()
  world.update(dt, walker.pos[1], walker.pos[3])
  walker.update(dt)
  xr.update()
  live.update(dt)
  xr.draw()
end

-- Click to capture the mouse for looking around, Escape to release it.
function M.event(e)
  if live.event(e) then return end
  if e.type == "mouse_down" and not live.touch.active then sb.input.capture_mouse(true) end
  if e.type == "key_down" and e.key == "Escape" then sb.input.capture_mouse(false) end
end

return M
