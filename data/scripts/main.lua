-- Entry point. The engine calls these functions; everything else is up to the scripts.
local hot = require("lib.hot")
local song = require("music.song")
local player = require("music.player")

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
  return true
end

function M.init()
  sb.log("Sonic Boom " .. sb.version .. " started on " .. sb.platform())
  sb.gfx.clear_color(0.05, 0.02, 0.08)
  M.load_song({ restart = true, immediate = true })
end

function M.update(dt)
  hot.update(dt)
  if sb.mtime(M.song_path) ~= song_mtime then M.load_song() end
  player.update()
end

return M
