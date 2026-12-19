-- The "sonic boom": a kick sends a glowing ring racing over the ground, kicks up dust and shakes
-- the camera of a player close enough to feel it.
local palette = require("world.palette")
local effects = require("world.effects")

local B = {
  speed = 18,     -- ring speed, metres per second
  duration = 0.7, -- seconds until a ring has faded
  reach = 30,     -- metres within which the camera shakes
  waves = {},
  count = 0,      -- shockwaves triggered so far
  shake = 0,      -- current camera shake strength, read by game/player.lua
  reduced = false, -- "less flashing" setting: dim rings, no shake
}

local function ring_mesh()
  local n, size = 34, 1 / 16 -- a ring of radius 1 m made of 1/16 m voxels
  local g = sb.gfx.voxels(n, 1, n)
  for z = 0, n - 1 do
    for x = 0, n - 1 do
      local d = math.sqrt((x - n / 2 + 0.5) ^ 2 + (z - n / 2 + 0.5) ^ 2)
      if d >= 14.5 and d <= 16.5 then sb.gfx.voxel_set(g, x, 0, z, palette.index("white")) end
    end
  end
  local mesh = sb.gfx.mesh_voxels(g, size, -n * size / 2, 0, -n * size / 2)
  sb.gfx.voxels_free(g)
  return mesh
end

-- Starts a shockwave at (x, y, z) with strength 0..1 (the note velocity).
function B.trigger(x, y, z, strength)
  B.mesh = B.mesh or ring_mesh()
  B.dust = B.dust or effects.spawn("dust", x, y, z)
  sb.gfx.emitter_set(B.dust, { pos = { x, y + 0.1, z } })
  sb.gfx.burst(B.dust, math.floor(20 * strength))
  B.waves[#B.waves + 1] = { inst = sb.gfx.instance(B.mesh), x = x, y = y + 0.05, z = z, t = 0, strength = strength }
  B.count = B.count + 1
end

-- Grows and fades the rings; px, pz is the listener, whose camera shakes with nearby booms.
function B.update(dt, px, pz)
  for i = #B.waves, 1, -1 do
    local w = B.waves[i]
    w.t = w.t + dt
    local r = 0.5 + w.t * B.speed
    if w.t >= B.duration then
      sb.gfx.remove(w.inst)
      table.remove(B.waves, i)
    else
      local fade = 1 - w.t / B.duration
      sb.gfx.place(w.inst, w.x, w.y, w.z, 0, r, 1 + fade * 3, r)
      sb.gfx.tint(w.inst, 1, 0.7, 0.4, fade * (B.reduced and 0.2 or 1.5) * w.strength)
      -- the ring passing the listener gives the shake
      local d = math.abs(math.sqrt((px - w.x) ^ 2 + (pz - w.z) ^ 2) - r)
      if d < 2 then B.shake = math.max(B.shake, w.strength * math.max(0, 1 - r / B.reach)) end
    end
  end
  B.shake = B.reduced and 0 or B.shake * math.exp(-dt * 10)
end

-- Removes every ring (song reload).
function B.clear()
  for _, w in ipairs(B.waves) do sb.gfx.remove(w.inst) end
  B.waves = {}
end

return B
