-- Touch targets: UI code draws buttons and sliders each frame; a touch hits those of the last frame.
local W = { items = {}, next = {} }

function W.scale()
  local w, h = sb.gfx.screen()
  return math.max(1, math.floor(math.min(w, h) / 360))
end

-- A labelled button; fn runs when it is touched.
function W.button(x, y, w, h, label, fn, lit)
  local s = W.scale()
  sb.gfx.rect(x, y, w, h, lit and 0.35 or 0.08, lit and 0.25 or 0.09, lit and 0.1 or 0.12, 0.85)
  local tw = #label * 8 * s
  sb.gfx.text(x + (w - tw) / 2, y + (h - 8 * s) / 2, label, s, 0.95, 0.9, 0.8)
  W.next[#W.next + 1] = { x = x, y = y, w = w, h = h, fn = fn, label = label }
end

-- A horizontal slider at frac (0..1); fn(frac) runs while a finger drags it.
function W.slider(x, y, w, h, frac, fn, lit)
  sb.gfx.rect(x, y, w, h, 0.1, 0.1, 0.12, 0.8)
  sb.gfx.rect(x, y, w * math.max(0, math.min(1, frac)), h, lit and 1 or 0.5, lit and 0.6 or 0.5, lit and 0.2 or 0.55, 0.9)
  W.next[#W.next + 1] = { x = x, y = y, w = w, h = h, fn = fn, slider = true }
end

-- Call once per frame after drawing: the targets just drawn become the touchable ones.
function W.frame() W.items, W.next = W.next, {} end

function W.hit(px, py)
  for i = #W.items, 1, -1 do
    local it = W.items[i]
    if px >= it.x and px < it.x + it.w and py >= it.y and py < it.y + it.h then return it end
  end
end

-- Runs a target touched (or dragged) at pixel x.
function W.press(it, px)
  if it.slider then it.fn(math.max(0, math.min(1, (px - it.x) / it.w))) else it.fn() end
end

return W
