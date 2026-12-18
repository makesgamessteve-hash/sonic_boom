-- Renderer and sb.gfx API: scene objects, error handling, and pixels of a known scene.
local T = require("test")
local world = require("world.world")
local walker = require("game.player")

local function lum(x, y)
  local r, g, b = sb.gfx.read_pixel(x, y)
  return r + g + b, r, g, b
end

T.test("the island and one machine per track are built", function()
  T.frames(2)
  T.ok(world.grid and world.mesh)
  T.eq(#world.machines, 6)
  local s = sb.gfx.stats()
  T.eq(s.height, 270)
  T.ok(s.width >= 479 and s.width <= 481)
  T.ok(s.draws >= 13, "terrain + 2 per machine, twice (shadow + geometry)")
  T.ok(s.triangles > 1000)
  T.eq(s.lights, 6)
end)

T.test("sky above, ground below", function()
  sb.gfx.camera({ pos = { 0, 10, 30 }, yaw = 0, pitch = 0, fov = 70 })
  sb.gfx.environment({ sun_color = { 0.5, 0.5, 0.5 }, sky = { 0.2, 0.4, 0.9 }, fog_density = 0 })
  walker.update = function() end -- keep the camera where the test put it
  require("world.conductor").update = function() end -- and the environment
  require("game.live").update = function() end -- and no HUD over the pixels
  T.frames(2)
  local _, r, _, b = lum(160, 5)
  T.ok(b > r, "sky is blue")
  local _, r2, g2, b2 = lum(160, 175)
  T.ok(g2 > b2 and g2 > r2, "grass is green")
end)

T.test("settings change the internal resolution and exposure", function()
  sb.gfx.settings({ height = 135, dither = 0, exposure = 0.0 })
  T.frames(1)
  T.eq(sb.gfx.stats().height, 135)
  T.ok(lum(160, 90) < 10, "zero exposure is black")
  sb.gfx.settings({ height = 10000, exposure = 1 })
  T.frames(1)
  T.eq(sb.gfx.stats().height, 1080)
  sb.gfx.settings({ height = 270, dither = 0.6 })
end)

T.test("environment and emissive tint", function()
  sb.gfx.environment({ sun_dir = { 0, 1, 0 }, sun_color = { 0, 0, 0 }, sky = { 0, 0, 0 }, ground = { 0, 0, 0 },
    fog_color = { 0, 0, 0 }, fog_density = 0, fog_height = 0.1, time = 3 })
  local box = sb.gfx.mesh_box(2, 2, 2, 3)
  local inst = sb.gfx.instance(box)
  sb.gfx.place(inst, 0, 9, 25, 0.3, 1)
  T.ok(sb.gfx.tint(inst, 1, 1, 1, 2))
  T.frames(1)
  local _, r, g, b = lum(160, 90)
  T.ok(r > 100 and g > 100 and b > 100, "glowing box in a black world")
  T.ok(sb.gfx.show(inst, false))
  T.frames(1)
  T.ok(lum(160, 90) < 30, "hidden box")
  sb.gfx.mesh_free(box)
  T.eq(sb.gfx.show(inst, true), false, "instances die with their mesh")
  sb.gfx.environment({ sun_dir = { 0.4, 0.7, 0.3 }, sun_color = { 3, 2.6, 2.1 }, sky = { 0.35, 0.5, 0.8 },
    ground = { 0.18, 0.14, 0.1 }, fog_color = { 0.5, 0.55, 0.65 }, fog_density = 0.01 })
end)

T.test("voxel grids", function()
  local g = sb.gfx.voxels(4, 4, 4)
  T.eq(sb.gfx.mesh_voxels(g, 1), nil, "empty grid has no mesh")
  sb.gfx.voxel_fill(g, 0, 0, 0, 3, 0, 3, 1)
  sb.gfx.voxel_set(g, 1, 1, 1, 6)
  T.eq(sb.gfx.voxel_get(g, 1, 1, 1), 6)
  local m = sb.gfx.mesh_voxels(g, 0.5, 1, 2, 3)
  T.ok(m)
  sb.gfx.mesh_free(m)
  sb.gfx.voxels_free(g)
  T.errors(function() sb.gfx.voxel_get(g, 0, 0, 0) end, "not a voxel grid")
  T.errors(function() sb.gfx.voxels(0, 1, 1) end, "bad voxel grid size")
  local grids = {}
  T.errors(function() for i = 1, 300 do grids[i] = sb.gfx.voxels(1, 1, 1) end end, "too many voxel grids")
  for _, id in ipairs(grids) do sb.gfx.voxels_free(id) end
end)

T.test("bad arguments and stale ids", function()
  T.errors(function() sb.gfx.palette(0, 1, 1, 1) end, "1..255")
  T.errors(function() sb.gfx.mesh_box(1, 1, 1, 300) end, "0..255")
  T.errors(function() sb.gfx.instance(9999) end, "not a mesh")
  T.eq(sb.gfx.place(9999, 0, 0, 0), false)
  T.eq(sb.gfx.tint(9999, 1, 1, 1), false)
  T.eq(sb.gfx.light_set(99, 0, 0, 0, 1, 1, 1, 1), false)
  sb.gfx.remove(9999)
  sb.gfx.light_free(99)
  sb.gfx.mesh_free(9999)
  local lights = {}
  T.errors(function() for i = 1, 40 do lights[i] = sb.gfx.light() end end, "too many lights")
  for _, l in ipairs(lights) do sb.gfx.light_free(l) end
  local l = sb.gfx.light()
  T.ok(sb.gfx.light_set(l, 0, 0, 0, 1, 1, 1, 0))
  sb.gfx.light_free(l)
end)

T.test("many instances grow the slot tables", function()
  local box = sb.gfx.mesh_box(1, 1, 1, 1)
  local ids = {}
  for i = 1, 100 do ids[i] = sb.gfx.instance(box) end
  T.ok(ids[100] > 64)
  sb.gfx.mesh_free(box)
end)

T.test("water covers the sea and can be turned off", function()
  sb.gfx.camera({ pos = { 0, 20, 120 }, yaw = 0, pitch = -1.2 })
  sb.gfx.environment({ water = { level = 0.8, color = { 0, 0.2, 0.3 }, clarity = 1 } })
  T.frames(1)
  local _, r, g, b = lum(160, 90)
  T.ok(b > r and g > r, "blue-green water below")
  sb.gfx.environment({ water = false })
  T.frames(1)
  local _, r2, _, b2 = lum(160, 90)
  T.ok(r2 ~= r or b2 ~= b, "no water: we see the ground color beneath the horizon")
  sb.gfx.environment({ water = true })
  sb.gfx.camera({ pos = { 0, -2, 120 }, pitch = 1.0 }) -- under water, looking up
  T.frames(1)
end)

T.test("particle emitters", function()
  local fx = require("world.effects")
  sb.gfx.camera({ pos = { 0, 20, 60 }, yaw = math.pi, pitch = 0 }) -- facing +z, away from the furnace smoke
  local e = fx.spawn("smoke", 0, 20, 65, { rate = 200, life = 0.5, life_spread = 0 })
  T.frames(10)
  T.ok(sb.gfx.stats().particles > 20)
  T.ok(sb.gfx.emitter_set(e, { active = false, size = { 1, 2 } }))
  sb.gfx.burst(e, 10)
  sb.gfx.emitter_free(e)
  T.eq(sb.gfx.emitter_set(e, {}), false)
  T.errors(function() fx.spawn("lava", 0, 0, 0) end, "unknown effect lava")
  local ids = {}
  T.errors(function() for i = 1, 70 do ids[i] = sb.gfx.emitter({}) end end, "too many emitters")
  for _, id in ipairs(ids) do sb.gfx.emitter_free(id) end
  T.frames(40)
  T.eq(sb.gfx.stats().particles, 0)
end)

T.test("quality tiers and bloom", function()
  for q = 0, 2 do
    sb.gfx.settings({ quality = q, bloom = q })
    T.frames(1)
  end
  sb.gfx.settings({ quality = 1, bloom = 0.5 })
end)

T.test("picking rays", function()
  sb.gfx.camera({ pos = { 0, 5, 0 }, yaw = 0, pitch = 0 })
  T.frames(1)
  local x, y, z = sb.gfx.ray()
  T.near(x, 0, 1e-3); T.near(y, 0, 1e-3); T.near(z, -1, 1e-3)
  local _, uy = sb.gfx.ray(160, 0)
  T.ok(uy > 0.3)
end)

T.test("shader compiler reports errors", function()
  local ok, err = sb.test.shader("void main() { gl_Position = vec4(0.0); }", "out vec4 c; void main() { c = vec4(1.0); }")
  T.ok(ok, err)
  ok, err = sb.test.shader("void main() { nope; }", "void main() {}")
  T.eq(ok, false); T.ok(#err > 0)
  ok, err = sb.test.shader("void main() { gl_Position = vec4(0.0); }", "void main() { nope; }")
  T.eq(ok, false); T.ok(#err > 0)
  -- link error: a fragment shader without main() compiles but cannot link
  ok, err = sb.test.shader("void main() { gl_Position = vec4(0.0); }", "out vec4 c; void helper() { c = vec4(1.0); }")
  T.eq(ok, false)
end)

T.test("screenshot", function()
  T.ok(sb.test.screenshot("render_test.png"))
end)

return T.run()
