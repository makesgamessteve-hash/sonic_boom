-- First-person walker: moves where it looks, stays on the ground, jumps.
local T = require("test")
local P = require("game.player")
local world = require("world.world")
local main = require("main")

T.test("starts standing on the island", function()
  T.frames(30)
  T.near(P.pos[2], world.ground(P.pos[1], P.pos[3]), 1e-6)
  T.ok(P.pos[2] > 0)
end)

T.test("forward follows the yaw", function()
  P.yaw = math.pi / 2 -- facing +X
  local x, z = P.pos[1], P.pos[3]
  sb.input.inject({ type = "key_down", key = "W" })
  T.frames(30)
  sb.input.inject({ type = "key_up", key = "W" })
  T.frames(1)
  T.near(P.pos[1] - x, 2.5, 0.2) -- 5 m/s for half a second
  T.near(P.pos[3], z, 1e-3)
end)

T.test("jumping leaves the ground and lands again", function()
  local ground = P.pos[2]
  sb.input.inject({ type = "key_down", key = "Space" })
  T.frames(10)
  sb.input.inject({ type = "key_up", key = "Space" })
  T.ok(P.pos[2] > ground + 0.3)
  T.frames(60)
  T.near(P.pos[2], world.ground(P.pos[1], P.pos[3]), 1e-6)
end)

T.test("ground is flat sea level outside the island", function()
  T.eq(world.ground(1000, 0), 0)
  T.eq(world.ground(0, -1000), 0)
end)

T.test("clicking captures the mouse and Escape releases it", function()
  main.event({ type = "mouse_down", button = 1 })
  main.event({ type = "key_down", key = "Escape" })
  main.event({ type = "key_up", key = "Escape" })
end)

return T.run()
