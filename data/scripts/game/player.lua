-- First-person walker: moves on the island surface and drives the camera.
local input = require("game.input")
local world = require("world.world")

local P = {
  pos = { 0, 0, 22 }, yaw = 0, pitch = -0.1, vy = 0,
  eye = 1.6, speed = 5, run = 2, jump = 5, gravity = 14,
}

function P.update(dt)
  local dyaw, dpitch = input.look(dt)
  P.yaw = P.yaw + dyaw
  P.pitch = math.max(-1.5, math.min(1.5, P.pitch + dpitch))
  local mx, mz = input.move()
  local speed = P.speed * (input.held("run") and P.run or 1) * dt
  local s, c = math.sin(P.yaw), math.cos(P.yaw)
  -- forward is (sin yaw, -cos yaw) and right is (cos yaw, sin yaw), matching the engine camera
  P.pos[1] = P.pos[1] + (s * mz + c * mx) * speed
  P.pos[3] = P.pos[3] + (-c * mz + s * mx) * speed
  local ground = world.ground(P.pos[1], P.pos[3])
  P.vy = P.vy - P.gravity * dt
  P.pos[2] = P.pos[2] + P.vy * dt
  if P.pos[2] <= ground then
    P.pos[2], P.vy = ground, 0
    if input.held("jump") then P.vy = P.jump end
  end
  sb.gfx.camera({ pos = { P.pos[1], P.pos[2] + P.eye, P.pos[3] }, yaw = P.yaw, pitch = P.pitch })
end

return P
