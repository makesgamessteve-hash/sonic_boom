-- Builds the voxel island the song lives on, and one machine per track whose look comes from
-- scripts/visuals/<look>.lua. Everything here is content: change the terrain or the sea freely.
local palette = require("world.palette")
local machine = require("world.machine")
local conductor = require("world.conductor")
local boom = require("world.boom")
local effects = require("world.effects")

local W = {
  size = 128,       -- island width in voxels
  voxel = 0.5,      -- metres per voxel
  height = 24,      -- grid height in voxels
  sea = 2,          -- voxel layer of the beach
  machines = {},
  error_fx = {},     -- emitters marking the machine whose code is broken
  error_track = nil,
  water = { level = 0.8, color = { 0.04, 0.2, 0.24 }, clarity = 1.5 },
}

-- Terrain height in voxels at voxel column (x, z): a round island with soft hills.
function W.column(x, z)
  local half = W.size / 2
  local dx, dz = (x - half) / half, (z - half) / half
  local r = math.sqrt(dx * dx + dz * dz)
  local hills = math.sin(x * 0.11) * math.cos(z * 0.09) * 2 + math.sin((x + z) * 0.05) * 1.5
  return math.max(0, math.floor((1 - r * r) * 8 + hills * (1 - r) + 0.5))
end

-- Ground height in metres at world (x, z); the island is centred on the origin.
function W.ground(x, z)
  local vx = math.floor(x / W.voxel + W.size / 2)
  local vz = math.floor(z / W.voxel + W.size / 2)
  if vx < 0 or vz < 0 or vx >= W.size or vz >= W.size then return 0 end
  return (W.column(vx, vz) + 1) * W.voxel
end

function W.build(song)
  sb.gfx.environment({ water = W.water })
  palette.apply()
  W.grid = sb.gfx.voxels(W.size, W.height, W.size)
  local grass, sand = palette.index("grass"), palette.index("sand")
  local stone, dirt = palette.index("stone"), palette.index("dirt")
  for z = 0, W.size - 1 do
    for x = 0, W.size - 1 do
      local h = W.column(x, z)
      sb.gfx.voxel_fill(W.grid, x, 0, z, x, h, z, h > 4 and stone or dirt)
      sb.gfx.voxel_set(W.grid, x, h, z, h <= W.sea and sand or grass)
    end
  end
  local off = -W.size * W.voxel / 2
  W.mesh = sb.gfx.mesh_voxels(W.grid, W.voxel, off, 0, off)
  W.terrain = sb.gfx.instance(W.mesh)
  W.place_machines(song)
end

-- The look preset for a track; a missing or broken preset falls back to the default look.
function W.look(name)
  local ok, look = pcall(require, "visuals." .. (name or "default"))
  if ok then return look end
  sb.log("look '" .. tostring(name) .. "': " .. tostring(look))
  return require("visuals.default")
end

function W.place_machines(song)
  W.show_error(nil)
  for _, m in ipairs(W.machines) do m:free() end
  boom.clear()
  W.machines = {}
  for i, t in ipairs(song and song.tracks or {}) do
    local x, z = t.at and t.at[1] or 0, t.at and t.at[3] or 0
    local m = machine.new(t, x, W.ground(x, z), z)
    m.look = W.look(t.look)
    m.look.build(m)
    m.look.update(m, 0)
    W.machines[i] = m
  end
end

-- Marks the machine of track name as broken (black smoke, red sparks); nil clears the mark.
function W.show_error(name)
  if name == W.error_track then return end
  for _, id in ipairs(W.error_fx) do sb.gfx.emitter_free(id) end
  W.error_fx, W.error_track = {}, name
  for _, m in ipairs(W.machines) do
    if m.track.name == name then
      W.error_fx = {
        effects.spawn("smoke", m.x, m.y + 1.5, m.z, { rate = 25, color0 = { 0.04, 0.04, 0.04, 0.8 } }),
        effects.spawn("sparks", m.x, m.y + 1.5, m.z, { rate = 15, color0 = { 1, 0.2, 0.1, 1 } }),
      }
    end
  end
end

-- Per frame: the conductor plays the world; px, pz is the listener for the shockwave's shake.
function W.update(dt, px, pz)
  conductor.update(dt, W.machines)
  boom.update(dt, px or 0, pz or 0)
end

return W
