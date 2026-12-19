-- Makes the world perform the song: notes pulse their machines, loudness drives their light and
-- the bloom, each section brings its mood, and the sun circles the sky once per song loop.
local player = require("music.player")
local moods = require("world.moods")

local C = {
  rate = 0.8, -- how fast the world blends into a new mood, per second
  env = nil,  -- the current blended mood
  cursor = 0, -- position in the synth's note log
  reduced = false, -- "less flashing" setting: softer note flashes, no bloom pumping
}

function C.mood_for(sec)
  return sec and (moods[sec.mood] or moods[sec.name]) or moods.day
end

-- Moves number (or array of numbers) a toward b by fraction k.
local function blend(a, b, k)
  if type(b) == "table" then
    local out = {}
    for i, v in ipairs(b) do out[i] = blend(a and a[i] or v, v, k) end
    return out
  end
  return (a or b) + (b - (a or b)) * k
end

local function song_beats(song)
  local bars = 0
  for _, sec in ipairs(song and song.sections or {}) do bars = bars + sec.bars end
  return bars > 0 and bars * song.beats_per_bar or 64
end

function C.update(dt, machines)
  local by_track = {}
  for _, m in ipairs(machines) do by_track[m.track.id] = m end
  -- shortcut: notes are logged when synthesized, so visuals lead the speakers by the device buffer
  -- (~20-50 ms); queue them against the audible position if that ever shows.
  local events
  events, C.cursor = sb.audio.events(C.cursor)
  for _, ev in ipairs(events) do
    local m = by_track[ev.track]
    if m then
      m.notes, m.pulse = m.notes + 1, C.reduced and 0.3 or 1
      m.look.note(m, ev)
    end
  end
  local a = sb.audio.analysis()
  for _, m in ipairs(machines) do
    m.time = m.time + dt
    m.pulse = math.max(0, m.pulse - dt * 4)
    m.level = m.level + (math.min(1, (a.tracks[m.track.id] or 0) * 4) - m.level) * math.min(1, dt * 10)
    m.active = player.plays(m.track)
    m.look.update(m, dt)
  end

  local target = C.mood_for(player.section)
  local k = C.env and math.min(1, dt * C.rate) or 1
  C.env = C.env or {}
  for key, v in pairs(target) do C.env[key] = blend(C.env[key], v, k) end
  local e, total = C.env, song_beats(player.song)
  local az, el = 2 * math.pi * (a.beat % total) / total, e.sun_height
  sb.gfx.environment({
    sun_dir = { math.cos(az) * math.cos(el), math.sin(el), math.sin(az) * math.cos(el) },
    sun_color = e.sun_color, sky = e.sky, ground = e.ground,
    fog_color = e.fog_color, fog_density = e.fog_density, fog_noise = e.fog_noise,
  })
  sb.gfx.settings({ bloom = e.bloom + (C.reduced and 0 or a.rms * 0.8) })
end

return C
