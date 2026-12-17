-- Builds the voxel island the song lives on, and one placeholder machine per track.
-- Everything here is content: change the palette, the terrain shape or the machine looks freely.
local effects = require("world.effects")

local W = {
  size = 128,       -- island width in voxels
  voxel = 0.5,      -- metres per voxel
  height = 24,      -- grid height in voxels
  sea = 2,          -- voxel layer of the beach
  palette = {
    grass = { 1, 0.30, 0.48, 0.20, 0, 0.9 },
    dirt = { 2, 0.42, 0.30, 0.20, 0, 0.95 },
    stone = { 3, 0.45, 0.45, 0.48, 0, 0.7 },
    sand = { 4, 0.80, 0.72, 0.50, 0, 0.9 },
    metal = { 5, 0.30, 0.32, 0.36, 0, 0.35 },
    glow = { 6, 1.00, 0.55, 0.20, 0.35, 0.5 },
  },
  machines = {},
  -- a warm, low evening sun so light shafts cut through the fog
  environment = {
    sun_dir = { -0.55, 0.28, -0.8 }, sun_color = { 3.2, 2.2, 1.4 },
    sky = { 0.3, 0.38, 0.6 }, ground = { 0.16, 0.12, 0.09 },
    fog_color = { 0.55, 0.55, 0.6 }, fog_density = 0.012, fog_height = 0.2, fog_noise = 0.5,
    water = { level = 0.8, color = { 0.04, 0.2, 0.24 }, clarity = 1.5 },
  },
  time = 0,
}

local function pal(name) return W.palette[name][1] end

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
  sb.gfx.environment(W.environment)
  for _, p in pairs(W.palette) do sb.gfx.palette(table.unpack(p)) end
  W.grid = sb.gfx.voxels(W.size, W.height, W.size)
  for z = 0, W.size - 1 do
    for x = 0, W.size - 1 do
      local h = W.column(x, z)
      sb.gfx.voxel_fill(W.grid, x, 0, z, x, h, z, pal(h > 4 and "stone" or "dirt"))
      sb.gfx.voxel_set(W.grid, x, h, z, pal(h <= W.sea and "sand" or "grass"))
    end
  end
  local off = -W.size * W.voxel / 2
  W.mesh = sb.gfx.mesh_voxels(W.grid, W.voxel, off, 0, off)
  W.terrain = sb.gfx.instance(W.mesh)
  W.base = sb.gfx.mesh_box(1.6, 1.2, 1.6, pal("metal"))
  W.core = sb.gfx.mesh_box(0.6, 0.6, 0.6, pal("glow"))
  W.place_machines(song)
end

-- shortcut: every track gets the same pedestal and glowing core; M5 gives each look its own model.
function W.place_machines(song)
  for _, m in ipairs(W.machines) do
    sb.gfx.remove(m.base)
    sb.gfx.remove(m.core)
    sb.gfx.light_free(m.light)
    for _, e in ipairs(m.effects) do sb.gfx.emitter_free(e) end
  end
  W.machines = {}
  for i, t in ipairs(song and song.tracks or {}) do
    local x, z = t.at and t.at[1] or 0, t.at and t.at[3] or 0
    local y = W.ground(x, z)
    local m = { track = t, base = sb.gfx.instance(W.base), core = sb.gfx.instance(W.core), light = sb.gfx.light(),
      pos = { x, y + 1.7, z }, effects = {} }
    sb.gfx.place(m.base, x, y, z)
    sb.gfx.place(m.core, x, y + 1.4, z, i)
    if t.look == "furnace" then
      m.fire = true
      m.effects = { effects.spawn("smoke", x, y + 2.8, z), effects.spawn("fire", x, y + 2.05, z),
        effects.spawn("sparks", x, y + 2.1, z) }
    end
    W.machines[i] = m
  end
  W.update(0)
end

-- Per-frame animation: fires flicker their light.
function W.update(dt)
  W.time = W.time + dt
  for i, m in ipairs(W.machines) do
    local f = m.fire and 2.5 + math.sin(W.time * 23 + i) * 0.4 + math.sin(W.time * 37) * 0.3 or 1
    sb.gfx.light_set(m.light, m.pos[1], m.pos[2], m.pos[3], f * 1.0, f * 0.5, f * 0.2, 6)
  end
end

return W
