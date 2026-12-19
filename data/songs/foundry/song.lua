-- "Foundry" — hard machine techno. CC BY 4.0, Sonic Boom contributors.
song {
  name = "Foundry",
  bpm = 132,
  key = "E minor",
  sections = {
    { name = "furnace", bars = 4, mood = "storm" },
    { name = "press", bars = 8, mood = "drop" },
    { name = "cooling", bars = 4, mood = "break" },
  },
  master = { gain = 0.75, reverb_size = 1.0, reverb_decay = 0.7, reverb_damp = 0.6 },
}

instrument "kick" (preset("kick", { drive = knob(0.4, 0, 1) }))
instrument "clap" (preset("clap"))
instrument "hat" (preset("hat", { d = knob(0.04, 0.01, 0.3) }))
instrument "acid" (preset("acid", { cutoff = knob(320, 60, 4000), res = knob(0.85, 0, 0.97), fenv = knob(4, 0, 8) }))
instrument "tom" (preset("tom", { gain = knob(0.7, 0, 1.5) }))
instrument "shaker" (preset("shaker"))
instrument "stab" (preset("pluck", { cutoff = knob(1400, 200, 6000), delay_mix = knob(0.25, 0, 1) }))

track "kick" {
  instrument = "kick", pattern = "x x x x",
  sections = { "furnace", "press" }, at = { 0, 0, -12 }, look = "furnace",
}
track "clap" {
  instrument = "clap", pattern = "~ x ~ x",
  sections = { "press" }, at = { 7, 0, -10 }, look = "bellows",
}
track "hat" {
  instrument = "hat", pattern = "[~ x]*4 | [~ x]*2 [x x] [~ x]",
  at = { -7, 0, -10 }, look = "spire",
}
track "acid" {
  instrument = "acid", octave = 2, pattern = "[e e5 e g] [e b e d5] | [e e e5 g] [a g e d]",
  sections = { "press", "cooling" }, at = { -10, 0, 0 }, look = "pool",
}
track "toms" {
  instrument = "tom", pattern = "~ ~ ~ [x x] | ~ ~ ~ ~ | ~ ~ ~ [x x] | ~ [x x] [x x] [x x?]",
  sections = { "furnace", "press" }, at = { 10, 0, 0 }, look = "drum",
}
track "shaker" {
  instrument = "shaker", pattern = "[x x x x]*4",
  sections = { "press" }, at = { 6, 0, 8 }, look = "spire",
}
track "stab" {
  instrument = "stab", octave = 4, pattern = "<e,g,b> ~ ~ <e,g,b> | ~ ~ <d,f#,a> ~",
  sections = { "cooling" }, at = { -6, 0, 8 }, look = "crystal",
}
