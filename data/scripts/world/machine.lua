-- A machine is the body of one song track in the world. Look presets in scripts/visuals/ build it
-- from parts with these helpers and animate it on notes; the conductor sets level, pulse and active.
local effects = require("world.effects")
local palette = require("world.palette")

local M = {}
M.__index = M
local meshes = {} -- shared meshes: boxes by size and material, voxel models by name

function M.new(track, x, y, z)
  return setmetatable({
    track = track, x = x, y = y, z = z, parts = {}, lights = {}, emitters = {},
    level = 0,    -- track loudness, about 0..1
    pulse = 0,    -- 1 on each note, decays to 0
    active = true, -- the track plays in the current section
    notes = 0, time = 0,
  }, M)
end

local function add_part(m, mesh, dx, dy, dz, yaw)
  local p = { inst = sb.gfx.instance(mesh), dx = dx or 0, dy = dy or 0, dz = dz or 0, yaw = yaw or 0 }
  m.parts[#m.parts + 1] = p
  m:move(p)
  return p
end

-- A box part of size sx, sy, sz in material mat, its base centre at (dx, dy, dz) from the machine.
function M:box(sx, sy, sz, mat, dx, dy, dz, yaw)
  local key = table.concat({ sx, sy, sz, mat }, ",")
  meshes[key] = meshes[key] or sb.gfx.mesh_box(sx, sy, sz, palette.index(mat))
  return add_part(self, meshes[key], dx, dy, dz, yaw)
end

-- A voxel part: fill(x, y, z) returns a material name or nil for each cell of an n*n*h grid,
-- voxels are size metres; built once per name and shared by every machine using it.
function M:model(name, n, h, size, fill, dx, dy, dz, yaw)
  if not meshes[name] then
    local g = sb.gfx.voxels(n, h, n)
    for z = 0, n - 1 do
      for y = 0, h - 1 do
        for x = 0, n - 1 do
          local mat = fill(x, y, z)
          if mat then sb.gfx.voxel_set(g, x, y, z, palette.index(mat)) end
        end
      end
    end
    meshes[name] = sb.gfx.mesh_voxels(g, size, -n * size / 2, 0, -n * size / 2)
    sb.gfx.voxels_free(g)
  end
  return add_part(self, meshes[name], dx, dy, dz, yaw)
end

-- A voxel part from the model file assets/models/<name>.lua (see tools/gen_models.py for the format).
function M:load(name, dx, dy, dz, yaw)
  local key = "assets/models/" .. name .. ".lua"
  local d, n = {}, 0
  if not meshes[key] then
    d = assert(load(assert(sb.read(key)), "@" .. key, "t", {}))() -- data only: no globals
    for _, layer in ipairs(d.layers) do
      n = math.max(n, #layer)
      for _, row in ipairs(layer) do n = math.max(n, #row) end
    end
  end
  return self:model(key, n, #(d.layers or {}), d.size, function(x, y, z)
    local row = d.layers[y + 1][z + 1]
    return row and d.legend[row:sub(x + 1, x + 1)]
  end, dx, dy, dz, yaw)
end

-- Places part p at its offset, scaled by sx, sy, sz and raised by lift metres.
function M:move(p, sx, sy, sz, lift)
  sb.gfx.place(p.inst, self.x + p.dx, self.y + p.dy + (lift or 0), self.z + p.dz, p.yaw, sx or 1, sy, sz)
end

function M:tint(p, r, g, b, emissive) sb.gfx.tint(p.inst, r, g, b, emissive or 0) end

-- A point light at an offset; set its brightness every frame with m:shine(light, intensity).
function M:light(dx, dy, dz, r, g, b, radius)
  local l = { id = sb.gfx.light(), color = { r, g, b }, dx = dx, dy = dy, dz = dz, radius = radius }
  self.lights[#self.lights + 1] = l
  self:shine(l, 1)
  return l
end

function M:shine(l, k, r, g, b)
  if r then l.color = { r, g, b } end
  sb.gfx.light_set(l.id, self.x + l.dx, self.y + l.dy, self.z + l.dz,
    l.color[1] * k, l.color[2] * k, l.color[3] * k, l.radius)
end

-- A particle effect from world/effects.lua at an offset; returns the emitter id.
function M:effect(name, dx, dy, dz, overrides)
  local id = effects.spawn(name, self.x + dx, self.y + dy, self.z + dz, overrides)
  self.emitters[#self.emitters + 1] = id
  return id
end

function M:free()
  for _, p in ipairs(self.parts) do sb.gfx.remove(p.inst) end
  for _, l in ipairs(self.lights) do sb.gfx.light_free(l.id) end
  for _, e in ipairs(self.emitters) do sb.gfx.emitter_free(e) end
  self.parts, self.lights, self.emitters = {}, {}, {}
end

-- Fully saturated color for hue h in 0..1 (pitch classes map to hues).
function M.hue(h)
  local function ch(o) return math.max(0, math.min(1, math.abs((h * 6 + o) % 6 - 3) - 1)) end
  return ch(0), ch(4), ch(2)
end

return M
