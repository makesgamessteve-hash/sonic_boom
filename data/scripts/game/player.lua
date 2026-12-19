-- First-person walker: moves on the island surface and drives the camera.
local input = require("game.input")
local world = require("world.world")
local boom = require("world.boom")

local P = {
  pos = { 0, 0, 22 }, yaw = 0, pitch = -0.1, vy = 0,
  eye = 1.6, speed = 5, run = 2, jump = 5, gravity = 14,
  frozen = false, -- true while an editor or menu has the keyboard
}

function P.update(dt)
  local dyaw, dpitch, mx, mz = 0, 0, 0, 0
  if not P.frozen then
    dyaw, dpitch = input.look(dt)
    mx, mz = input.move()
  end
  P.yaw = P.yaw + dyaw
  P.pitch = math.max(-1.5, math.min(1.5, P.pitch + dpitch))
  local speed = P.speed * (input.held("run") and P.run or 1) * dt
  local walk_yaw = sb.xr.active() and select(4, sb.xr.head()) or P.yaw -- in VR you walk where you look
  local s, c = math.sin(walk_yaw), math.cos(walk_yaw)
  -- forward is (sin yaw, -cos yaw) and right is (cos yaw, sin yaw), matching the engine camera
  P.pos[1] = P.pos[1] + (s * mz + c * mx) * speed
  P.pos[3] = P.pos[3] + (-c * mz + s * mx) * speed
  local ground = world.ground(P.pos[1], P.pos[3])
  P.vy = P.vy - P.gravity * dt
  P.pos[2] = P.pos[2] + P.vy * dt
  if P.pos[2] <= ground then
    P.pos[2], P.vy = ground, 0
    if input.held("jump") and not P.frozen then P.vy = P.jump end
  end
  if sb.xr.active() then -- the headset adds the eye height and the head's turn; no shaking in VR
    sb.gfx.camera({ pos = { P.pos[1], P.pos[2], P.pos[3] }, yaw = P.yaw, pitch = 0 })
    return
  end
  local shake = boom.shake * 0.15 -- metres / radians of jitter at full strength
  local function jitter() return (math.random() * 2 - 1) * shake end
  sb.gfx.camera({ pos = { P.pos[1] + jitter(), P.pos[2] + P.eye + jitter(), P.pos[3] + jitter() },
    yaw = P.yaw + jitter() * 0.2, pitch = P.pitch + jitter() * 0.3 })
end

return P
