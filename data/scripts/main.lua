-- Entry point. The engine calls these functions; everything else is up to the scripts.
local M = {}

function M.init()
  sb.log("Sonic Boom " .. sb.version .. " started on " .. sb.platform())
  sb.gfx.clear_color(0.05, 0.02, 0.08)
end

function M.update(dt)
end

return M
