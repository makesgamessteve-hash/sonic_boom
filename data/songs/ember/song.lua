-- "Ember" — the first Sonic Boom song. CC BY 4.0, Sonic Boom contributors.
-- Edit anything here while the game runs: changes play from the next bar.
-- A track's `at` places its machine and `look` picks scripts/visuals/<look>.lua. Each section
-- uses the mood (sky, sun, fog) in scripts/world/moods.lua with its name, or the one in its `mood`.
song {
  name = "Ember",
  bpm = 124,
  key = "D minor",
  sections = {
    { name = "intro", bars = 4 },
    { name = "build", bars = 4 },
    { name = "drop", bars = 8 },
    { name = "break", bars = 4 },
  },
  master = { gain = 0.8, reverb_size = 1.4, reverb_decay = 0.82, reverb_damp = 0.5 },
}

instrument "kick" (preset("kick"))
instrument "snare" (preset("clap"))
instrument "hat" (preset("hat"))
instrument "bass" (preset("bass", { cutoff = knob(380, 60, 4000), fenv = knob(2, 0, 6) }))
instrument "pad" (preset("pad", { cutoff = knob(1200, 200, 6000) }))
instrument "arp" (preset("pluck", { cutoff = knob(900, 200, 6000), delay_mix = knob(0.35, 0, 1) }))

track "kick" {
  instrument = "kick", pattern = "x ~ x ~ | x ~ x [~ x]",
  sections = { "build", "drop" }, at = { -6, 0, -10 }, look = "furnace",
}
track "snare" {
  instrument = "snare", pattern = "~ x ~ x",
  sections = { "drop" }, at = { 6, 0, -10 }, look = "bellows",
}
track "hat" {
  instrument = "hat", pattern = "[~ x]*4 | [~ x]*3 [x x?]",
  at = { 0, 0, -16 }, look = "spire",
}
track "bass" {
  instrument = "bass", octave = 2, pattern = "d ~ d [f d] | ~ d a1 [c ~] | bb1 ~ bb1 [d bb1] | a1 ~ a1 [c# e]",
  sections = { "build", "drop" }, at = { -10, 0, 0 }, look = "pool",
}
track "pad" {
  instrument = "pad", octave = 3, pattern = "<d,f,a d,f,bb> _ _ _ | <c,e,a c#,e,a> _ _ _",
  sections = { "intro", "build", "break" }, at = { 10, 0, 0 }, look = "fog",
}
track "arp" {
  instrument = "arp", octave = 4, pattern = "[d f a d5] [f a d5 f5] | [c e a c5] [e a c#5 e5]",
  sections = { "drop", "break" }, at = { 0, 0, 10 }, look = "crystal",
}
