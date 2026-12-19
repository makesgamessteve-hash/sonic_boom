-- "Lanterns" — a festival under paper lights. CC BY 4.0, Sonic Boom contributors.
song {
  name = "Lanterns",
  bpm = 108,
  key = "G major",
  sections = {
    { name = "dusk", bars = 4 },
    { name = "festival", bars = 8, mood = "drop" },
    { name = "night", bars = 4, mood = "break" },
  },
  master = { gain = 0.8, reverb_size = 1.5, reverb_decay = 0.85, reverb_damp = 0.5 },
}

instrument "tom" (preset("tom"))
instrument "rim" (preset("sampler", { sample = "assets/sounds/rim.wav", gain = knob(0.5, 0, 1) }))
instrument "shaker" (preset("shaker"))
instrument "pluck" (preset("pluck", { cutoff = knob(1600, 200, 6000) }))
instrument "bell" (preset("bell"))
instrument "voice" (preset("vox", { cutoff = knob(2500, 300, 6000) }))
instrument "gong" (preset("gong"))
instrument "bass" (preset("bass", { cutoff = knob(500, 60, 3000) }))

track "tom" {
  instrument = "tom", pattern = "x ~ [~ x] ~ | x [~ x] ~ x",
  sections = { "festival" }, at = { -8, 0, -10 }, look = "drum",
}
track "rim" {
  instrument = "rim", pattern = "~ x ~ [x x?]",
  sections = { "festival" }, at = { 8, 0, -10 }, look = "bellows",
}
track "shaker" {
  instrument = "shaker", pattern = "[x x? x x]*4",
  sections = { "festival", "night" }, at = { 0, 0, -14 }, look = "spire",
}
track "pluck" {
  instrument = "pluck", octave = 4, pattern = "[g b d5 b] [a c5 e5 c5] | [b d5 g5 d5] [a c5 f#5 d5]",
  sections = { "dusk", "festival" }, at = { -11, 0, 2 }, look = "crystal",
}
track "bell" {
  instrument = "bell", octave = 5, pattern = "d ~ ~ b4 | ~ ~ g4 ~",
  sections = { "dusk", "night" }, at = { 11, 0, 2 }, look = "lantern",
}
track "voice" {
  instrument = "voice", pattern = "g4 _ a4 b4 | d5 _ b4 _ | c5 _ b4 a4 | g4 _ _ _",
  sections = { "festival" }, at = { 0, 0, 10 }, look = "lantern",
}
track "gong" {
  instrument = "gong", octave = 3, pattern = "g3 ~ ~ ~ | ~ ~ ~ ~ | ~ ~ ~ ~ | ~ ~ ~ ~",
  sections = { "night", "dusk" }, at = { -6, 0, 12 }, look = "gong",
}
track "bass" {
  instrument = "bass", octave = 2, pattern = "g ~ g d | a ~ a e | b ~ b f# | a ~ d ~",
  sections = { "festival" }, at = { 6, 0, 12 }, look = "pool",
}
