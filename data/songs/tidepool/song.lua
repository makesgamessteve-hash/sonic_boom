-- "Tidepool" — slow water music. CC BY 4.0, Sonic Boom contributors.
song {
  name = "Tidepool",
  bpm = 84,
  key = "F major",
  sections = {
    { name = "shore", bars = 4, mood = "calm" },
    { name = "under", bars = 8, mood = "deep" },
    { name = "surface", bars = 4, mood = "dusk" },
  },
  master = { gain = 0.8, reverb_size = 1.8, reverb_decay = 0.9, reverb_damp = 0.4 },
}

instrument "drops" (preset("drop", { delay_mix = knob(0.4, 0, 1) }))
instrument "pad" (preset("pad", { cutoff = knob(900, 200, 5000) }))
instrument "gong" (preset("gong", { cutoff = knob(3000, 300, 8000) }))
instrument "voice" (preset("vox", { gain = knob(0.45, 0, 1) }))
instrument "shaker" (preset("shaker"))
instrument "bass" (preset("bass", { cutoff = knob(250, 60, 2000), fenv = knob(1, 0, 6) }))

track "drops" {
  instrument = "drops", pattern = "[f5 ~ c5 ~] [a4 ~ ~ c5] | [d5 ~ ~ f5] [~ c5 ~ ~]",
  at = { 0, 0, -12 }, look = "lantern",
}
track "pad" {
  instrument = "pad", octave = 3, pattern = "<f,a,c5> _ _ _ | <d,f,a> _ _ _ | <bb2,d,f> _ _ _ | <c,e,g> _ _ _",
  at = { 10, 0, -2 }, look = "fog",
}
track "gong" {
  instrument = "gong", pattern = "x ~ ~ ~ | ~ ~ ~ ~ | ~ ~ ~ ~ | ~ ~ ~ ~",
  sections = { "under" }, at = { -10, 0, -4 }, look = "gong",
}
track "voice" {
  instrument = "voice", pattern = "a4 _ _ ~ | f4 _ g4 _ | d4 _ _ ~ | e4 _ _ _",
  sections = { "under", "surface" }, at = { -6, 0, 8 }, look = "lantern",
}
track "shaker" {
  instrument = "shaker", pattern = "[~ x]*4",
  sections = { "under" }, at = { 6, 0, 8 }, look = "spire",
}
track "bass" {
  instrument = "bass", octave = 2, pattern = "f _ ~ ~ | d _ ~ ~ | bb1 _ ~ ~ | c _ ~ ~",
  sections = { "under", "surface" }, at = { 0, 0, 2 }, look = "pool",
}
