-- Touch controls: a virtual stick on the left half, drag on the right half to look, tap to pick,
-- and on-screen buttons and sliders (ui/widgets.lua). Turns on with the first touch.
local widgets = require("ui.widgets")

local T = {
  active = false,
  stick = nil,       -- { id, x, y } finger holding the stick, start in pixels
  look = nil,        -- { id, x, y, t } finger looking around
  drag = nil,        -- { id, item } finger on a widget
  stick_radius = 0.12, -- of the screen height
  look_speed = 4,    -- radians per screen width dragged
  tap_time = 0.3, tap_move = 0.02,
}

-- Turns touch mode on: big buttons, and the light graphics tier phones need.
function T.enable()
  if T.active then return end
  T.active = true
  sb.gfx.settings({ quality = 0, height = 180 })
  sb.log("touch controls on")
end

local function finger(id)
  if not id then return nil end
  for _, t in ipairs(sb.input.touches()) do
    if t.id == id then return t end
  end
end

-- Handles touch_down/up. Returns used, and the pixel position of a tap (play: a short touch on the
-- right half; other modes: any touch that misses a widget).
function T.event(e, play)
  if e.type ~= "touch_down" and e.type ~= "touch_up" then return false end
  local w, h = sb.gfx.screen()
  local px, py = e.x * w, e.y * h
  if e.type == "touch_down" then
    if not T.touched then sb.log("first touch") end
    T.touched = true
    T.enable()
    local it = widgets.hit(px, py)
    if it then
      T.drag = { id = e.id, item = it }
      widgets.press(it, px)
    elseif not play then
      return true, px, py
    elseif e.x < 0.5 and not T.stick then
      T.stick = { id = e.id, x = px, y = py }
    elseif not T.look then
      T.look = { id = e.id, x = px, y = py, t = sb.time() }
    end
    return true
  end
  if T.drag and T.drag.id == e.id then T.drag = nil end
  if T.stick and T.stick.id == e.id then T.stick = nil end
  if T.look and T.look.id == e.id then
    local l = T.look
    T.look = nil
    if sb.time() - l.t < T.tap_time and math.abs(px - l.x) + math.abs(py - l.y) < T.tap_move * h then
      return true, px, py
    end
  end
  return true
end

-- Per frame: drops fingers that vanished (cancelled touches) and drags sliders.
function T.update()
  if T.stick and not finger(T.stick.id) then T.stick = nil end
  if T.look and not finger(T.look.id) then T.look = nil end
  local d = T.drag and finger(T.drag.id)
  if T.drag and not d then T.drag = nil end
  if d and T.drag.item.slider then widgets.press(T.drag.item, d.x * sb.gfx.screen()) end
end

-- Stick strafe and forward in -1..1.
function T.move()
  local f = T.stick and finger(T.stick.id)
  if not f then return 0, 0 end
  local w, h = sb.gfx.screen()
  local r = T.stick_radius * h
  local x, y = (f.x * w - T.stick.x) / r, -(f.y * h - T.stick.y) / r
  local len = math.sqrt(x * x + y * y)
  if len > 1 then x, y = x / len, y / len end
  return x, y
end

-- Yaw and pitch change from the look finger's movement this frame.
function T.turn()
  local f = T.look and finger(T.look.id)
  if not f then return 0, 0 end
  local w, h = sb.gfx.screen()
  return f.dx * T.look_speed, -f.dy * T.look_speed * h / w
end

-- Draws the stick so the player sees where it is.
function T.draw()
  if not T.stick then return end
  local _, h = sb.gfx.screen()
  local r = T.stick_radius * h
  local x, y = T.move()
  sb.gfx.rect(T.stick.x - r, T.stick.y - r, 2 * r, 2 * r, 1, 1, 1, 0.12)
  sb.gfx.rect(T.stick.x + x * r - r / 3, T.stick.y - y * r - r / 3, r * 2 / 3, r * 2 / 3, 1, 1, 1, 0.35)
end

return T
