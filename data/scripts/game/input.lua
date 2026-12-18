-- Maps raw input (keyboard, mouse, gamepad, touch) to game actions. Edit the bindings freely.
local touch = require("game.touch")
local I = {
  bindings = {
    forward = { "W", "Up" }, back = { "S", "Down" }, left = { "A", "Left" }, right = { "D", "Right" },
    jump = { "Space" }, run = { "Left Shift" }, interact = { "E" },
  },
  pad_bindings = { jump = "a", interact = "x", run = "leftstick" },
  deadzone = 0.2,
  mouse_sensitivity = 0.0025, -- radians per mouse pixel
  pad_look_speed = 2.5,       -- radians per second at full stick
}

local function deadzone(v)
  if math.abs(v) < I.deadzone then return 0 end
  return v
end

function I.held(action)
  for _, key in ipairs(I.bindings[action] or {}) do
    if sb.input.down(key) then return true end
  end
  local pad = I.pad_bindings[action]
  return pad ~= nil and sb.input.button(pad)
end

-- Strafe (x) and forward (y) in -1..1, length clamped to 1.
function I.move()
  local x = (I.held("right") and 1 or 0) - (I.held("left") and 1 or 0) + deadzone(sb.input.axis("leftx"))
  local y = (I.held("forward") and 1 or 0) - (I.held("back") and 1 or 0) - deadzone(sb.input.axis("lefty"))
  local tx, ty = touch.move()
  x, y = x + tx, y + ty
  local len = math.sqrt(x * x + y * y)
  if len > 1 then x, y = x / len, y / len end
  return x, y
end

-- Yaw and pitch change in radians for this frame (positive yaw = turn right, positive pitch = look up).
function I.look(dt)
  local dx, dy = sb.input.mouse()
  local yaw = dx * I.mouse_sensitivity + deadzone(sb.input.axis("rightx")) * I.pad_look_speed * dt
  local pitch = -dy * I.mouse_sensitivity - deadzone(sb.input.axis("righty")) * I.pad_look_speed * dt
  local tyaw, tpitch = touch.turn()
  return yaw + tyaw, pitch + tpitch
end

return I
