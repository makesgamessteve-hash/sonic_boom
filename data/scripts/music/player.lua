-- Plays a compiled song on the synth: instruments, loops, and the section arrangement.
-- Section changes happen sample-accurately in the synth; this module only reports them.
local P = { song = nil, section = nil, listeners = {}, volume = 1 }

local function plays_in(track, sec)
  if not track.sections then return true end
  for _, name in ipairs(track.sections) do
    if name == sec.name then return true end
  end
  return false
end

-- Applies song to the synth. Patterns switch at the next bar so a running loop never stutters.
function P.play(song, opts)
  opts = opts or {}
  local old = P.song
  P.song = song
  sb.audio.tempo(song.bpm)
  P.set_volume(P.volume)
  -- seek first: pattern swaps are scheduled from the current beat, so the old position would delay them
  if opts.restart then sb.audio.seek(0) end
  for id, t in ipairs(song.tracks) do
    t.id = id
    sb.audio.instrument(id, song.instruments[t.instrument])
    sb.audio.pattern(id, t.compiled.events, t.compiled.length, opts.immediate and 0 or song.beats_per_bar)
  end
  for id = #song.tracks + 1, old and #old.tracks or 0 do sb.audio.clear(id) end
  local sections = {}
  for i, sec in ipairs(song.sections) do
    local ids = {}
    for _, t in ipairs(song.tracks) do
      if plays_in(t, sec) then ids[#ids + 1] = t.id end
    end
    sections[i] = { bars = sec.bars, tracks = ids }
  end
  sb.audio.arrangement(song.beats_per_bar, sections)
  P.section = nil
  P.update()
end

-- Sets the player's volume (0..1), which scales the song's master gain.
function P.set_volume(v)
  P.volume = v
  local m = {}
  for k, x in pairs(P.song and P.song.master or {}) do m[k] = x end
  m.gain = (m.gain or 0.8) * v
  sb.audio.master(m)
end

-- True when track plays in the current section (or no section is known yet).
function P.plays(track) return not P.section or plays_in(track, P.section) end

function P.on_section(fn) P.listeners[#P.listeners + 1] = fn end

-- Called every frame; notifies listeners when the playing section changes.
function P.update()
  if not P.song then return end
  local _, index = sb.audio.beat()
  local sec = index and P.song.sections[index]
  if sec ~= P.section then
    P.section = sec
    for _, fn in ipairs(P.listeners) do fn(sec) end
  end
end

function P.track(name)
  for _, t in ipairs(P.song and P.song.tracks or {}) do
    if t.name == name then return t end
  end
end

return P
