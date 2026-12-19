-- "First Steps" — the Sonic Boom tutorial. CC BY 4.0, Sonic Boom contributors.
-- Read this file top to bottom while it plays. Every lesson is something to try in the world.
--
--  1. WALK: W A S D (or the left stick, or the left half of a touch screen). Click to look around.
--  2. TUNE: aim the crosshair at the pool of liquid (the bass). Its knobs appear on the right.
--     Scroll the mouse wheel to turn the knob, Q picks the next knob. The number below changes
--     too: knobs write themselves back into this file.
--  3. CODE: aim at the furnace and press Tab. Change `pattern = "x ~ x ~"` to "x x x x",
--     press Ctrl+S, Escape. The new beat starts on the next bar.
--  4. BUILD: press B and pick a machine. It is added at the bottom of this file, in front of you.
--  5. ARRANGE: press M, "Add section". Sections play in order and loop; a track only plays in
--     the sections listed in its `sections` (or in all of them when it has none).
--  6. BREAK IT: type nonsense into a pattern and save. The machine smokes and the error shows
--     at the top; the last good version keeps playing until you fix it.
--  7. MORE: M lists the other demo songs and exports WAVs; O opens the settings (volume, keys,
--     subtitles for the music, less flashing).
song {
  name = "First Steps",
  bpm = 100,
  key = "A minor",
  sections = {
    { name = "intro", bars = 4, mood = "calm" }, -- `mood` picks the sky from scripts/world/moods.lua
    { name = "groove", bars = 8, mood = "build" },
  },
  master = { gain = 0.8, reverb_size = 1.2, reverb_decay = 0.8, reverb_damp = 0.5 },
}

-- An instrument starts from a preset in scripts/music/instruments.lua; knob(value, min, max)
-- makes a parameter turnable in the world.
instrument "kick" (preset("kick"))
instrument "bass" (preset("bass", { cutoff = knob(500, 60, 4000), res = knob(0.3, 0, 0.9) }))
instrument "tom" (preset("tom")) -- samplers play a WAV from assets/sounds/
instrument "bell" (preset("bell", { gain = knob(0.25, 0, 0.6) }))

-- Patterns: x = a hit, ~ = rest, [a b] squeezes notes into one step, | starts the next bar,
-- note names like a2 or c#4 play pitches, <a,c,e> is a chord and _ holds the note before.
track "kick" {
  instrument = "kick", pattern = "x ~ x ~",
  sections = { "groove" }, at = { -5, 0, -8 }, look = "furnace", -- `at` is x, y, z in metres
}
track "bass" {
  instrument = "bass", octave = 2, pattern = "a ~ a [c a] | g ~ e ~",
  at = { 5, 0, -8 }, look = "pool",
}
track "tom" {
  instrument = "tom", pattern = "~ ~ ~ [x x] | ~ x ~ ~",
  sections = { "groove" }, at = { -8, 0, 0 }, look = "drum",
}
track "bell" {
  instrument = "bell", octave = 4, pattern = "e5 ~ c5 ~ | a4 ~ ~ ~",
  at = { 8, 0, 0 }, look = "lantern",
}
