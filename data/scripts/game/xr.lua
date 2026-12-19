-- VR in the browser (WebXR). The left stick walks and the right stick turns (game/input.lua). The right
-- hand's laser points: the trigger selects machines and presses panel buttons, the squeeze grabs the
-- selected knob (twist the hand to turn it). A: next knob, B: code, X: build, Y: songs. The 2D
-- overlay is a panel above the left wrist, or in front of you while a menu, the code or the grid is open.
local touch = require("game.touch")
local live = require("game.live")
local widgets = require("ui.widgets")
local editor = require("ui.editor")
local menu = require("ui.menu")
local keyboard = require("ui.keyboard")
local palette = require("world.palette")

local X = {
  on = false,
  reach = 6,           -- metres the laser shows when it hits nothing
  wrist_width = 0.36,  -- panel widths in metres
  front_width = 1.3,
  front_distance = 1.0,
  height = 240,        -- internal rows per eye
  panel = nil,         -- { pos, x, y, z axes, w, h } of the panel shown this frame
  fixed = nil,         -- the panel placed in front of you while a menu or the code is open
  hit = nil,           -- panel pixel under the laser: { px, py }
  held = {},           -- buttons held last frame, by name
  grab = nil,          -- { knob, value, roll } while the squeeze holds a knob
  drag = nil,          -- a slider held by the trigger
}

local PANEL_W, PANEL_H = 960, 540

local function sub(a, b) return { a[1] - b[1], a[2] - b[2], a[3] - b[3] } end
local function dot(a, b) return a[1] * b[1] + a[2] * b[2] + a[3] * b[3] end

-- A vertical panel at pos turned to face the point `to`, w metres wide.
local function facing(pos, to, w)
  local dx, dz = to[1] - pos[1], to[3] - pos[3]
  local len = math.max(1e-6, math.sqrt(dx * dx + dz * dz))
  local z = { dx / len, 0, dz / len }
  return { pos = pos, x = { z[3], 0, -z[1] }, y = { 0, 1, 0 }, z = z, w = w, h = w * PANEL_H / PANEL_W }
end

function X.matrix(p)
  return { p.x[1], p.x[2], p.x[3], 0, p.y[1], p.y[2], p.y[3], 0, p.z[1], p.z[2], p.z[3], 0,
           p.pos[1], p.pos[2], p.pos[3], 1 }
end

-- World position of panel pixel (px, py), for pointing at it.
function X.point(px, py)
  local p = X.panel
  local u, v = (px / PANEL_W - 0.5) * p.w, (0.5 - py / PANEL_H) * p.h
  return { p.pos[1] + p.x[1] * u + p.y[1] * v, p.pos[2] + p.x[2] * u + p.y[2] * v, p.pos[3] + p.x[3] * u + p.y[3] * v }
end

-- Where the ray (o, d) meets the panel: pixel x, y and distance, or nil.
function X.panel_hit(o, d)
  local p = X.panel
  local den = dot(d, p.z)
  if den >= 0 then return nil end
  local t = dot(sub(p.pos, o), p.z) / den
  local hit = { o[1] + d[1] * t, o[2] + d[2] * t, o[3] + d[3] * t }
  local u, v = dot(sub(hit, p.pos), p.x), dot(sub(hit, p.pos), p.y)
  if math.abs(u) > p.w / 2 or math.abs(v) > p.h / 2 then return nil end
  return (u / p.w + 0.5) * PANEL_W, (0.5 - v / p.h) * PANEL_H, t
end

local function head()
  local x, y, z, yaw = sb.xr.head()
  return { x, y, z }, yaw
end

-- Panel above the left wrist in play, else fixed in front of where you looked when it opened.
local function place_panel(mode, left)
  local eye, yaw = head()
  if mode ~= "play" then
    if not X.fixed then
      local pos = { eye[1] + math.sin(yaw) * X.front_distance, eye[2] - 0.1, eye[3] - math.cos(yaw) * X.front_distance }
      X.fixed = facing(pos, eye, X.front_width)
    end
    X.panel = X.fixed
    return
  end
  X.fixed = nil
  local pos = left and { left.grip[13], left.grip[14] + 0.15, left.grip[15] }
    or { eye[1] + math.sin(yaw) * 0.6, eye[2] - 0.45, eye[3] - math.cos(yaw) * 0.6 }
  X.panel = facing(pos, eye, X.wrist_width)
end

local function edge(name, down)
  local was = X.held[name]
  X.held[name] = down
  return down and not was, not down and was
end

local function show_laser(hand, len, hot)
  if not X.laser then X.laser = sb.gfx.instance(sb.gfx.mesh_box(0.015, 0.015, 1, palette.index("white"))) end
  local a = hand.aim
  -- the box's base sits on the hand's axis and it reaches len metres forward (-z)
  local m = { table.unpack(a) }
  for r = 1, 3 do m[12 + r] = a[12 + r] - a[4 + r] * 0.0075 - a[8 + r] * len / 2 end
  sb.gfx.transform(X.laser, m, 1, 1, len)
  sb.gfx.tint(X.laser, hot and 1 or 0.5, hot and 0.4 or 0.8, hot and 0.2 or 1, 1.5)
  sb.gfx.show(X.laser, true)
end

local function stop()
  X.on, X.panel, X.fixed, X.grab, X.drag, X.hit = false, nil, nil, nil, nil, nil
  editor.reserve = 0
  sb.xr.panel(nil)
  if X.laser then sb.gfx.show(X.laser, false) end
  sb.log("vr off")
end

-- Per frame, before live.update: panel, laser, buttons.
function X.update()
  if not sb.xr.active() then
    if X.on then stop() end
    return
  end
  if not X.on then
    X.on = true
    touch.enable() -- big buttons and the light graphics tier
    sb.gfx.settings({ height = X.height })
    sb.log("vr on")
  end
  local mode = live.mode()
  local left, right = sb.xr.hand(1), sb.xr.hand(2)
  place_panel(mode, left)
  sb.xr.panel(X.matrix(X.panel), X.panel.w)
  editor.reserve = keyboard.height()

  X.hit = nil
  if not right then
    if X.laser then sb.gfx.show(X.laser, false) end
  else
    local px, py, pt = X.panel_hit(right.pos, right.dir)
    local m, mt = live.pick_ray(right.pos[1], right.pos[2], right.pos[3], right.dir[1], right.dir[2], right.dir[3])
    if px and (not mt or pt < mt) then X.hit, m = { px, py }, nil end
    show_laser(right, (X.hit and pt) or mt or X.reach, X.hit or m)

    local down, up = edge("trigger", right.trigger > 0.5)
    if down then
      local it = X.hit and widgets.hit(X.hit[1], X.hit[2])
      if it then
        widgets.press(it, X.hit[1])
        X.drag = it.slider and it
      elseif X.hit then
        live.tap(X.hit[1], X.hit[2], mode)
      elseif mode == "play" then
        live.tapped = m and m.track.name
      elseif mode == "menu" then
        menu.close()
      end
    elseif up then
      X.drag = nil
    elseif X.drag and X.hit then
      widgets.press(X.drag, X.hit[1])
    end

    local grab, release = edge("squeeze", right.squeeze > 0.5)
    local k = live.knobs()[live.knob]
    if grab and k then X.grab = { i = live.knob, value = k.knob.value, roll = right.roll } end
    if release then X.grab = nil end
    if X.grab and k then -- twisting clockwise by half a turn sweeps the whole range
      live.set(X.grab.i, X.grab.value - (right.roll - X.grab.roll) / math.pi * (k.knob.max - k.knob.min))
    end
    local a = edge("a", right.a > 0.5)
    if a and mode == "play" then live.event({ type = "key_down", key = "Q" }) end
    if edge("b", right.b > 0.5) then
      if mode == "edit" then live.event({ type = "key_down", key = "Escape" }) else live.code() end
    end
  end
  if left then
    if edge("x", left.a > 0.5) then
      if mode == "menu" then menu.close() elseif mode == "play" then live.build_menu() end
    end
    if edge("y", left.b > 0.5) then
      if mode == "menu" then menu.close() elseif mode == "play" then live.song_menu() end
    end
  end
end

-- After live.update: the keyboard under the code, and the laser's dot on the panel.
function X.draw()
  if not X.on then return end
  if live.mode() == "edit" then
    keyboard.draw(function(t) editor.insert(t) end, function(k) editor.key({ key = k }) end)
  end
  if X.hit then sb.gfx.rect(X.hit[1] - 3, X.hit[2] - 3, 6, 6, 1, 0.4, 0.2, 1) end
end

return X
