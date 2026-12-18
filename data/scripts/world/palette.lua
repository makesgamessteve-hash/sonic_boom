-- Material palette shared by the terrain and the machines: name = { index, r, g, b, emissive, roughness }.
local P = {
  grass = { 1, 0.30, 0.48, 0.20, 0, 0.9 },
  dirt = { 2, 0.42, 0.30, 0.20, 0, 0.95 },
  stone = { 3, 0.45, 0.45, 0.48, 0, 0.7 },
  sand = { 4, 0.80, 0.72, 0.50, 0, 0.9 },
  metal = { 5, 0.30, 0.32, 0.36, 0, 0.35 },
  glow = { 6, 1.00, 0.55, 0.20, 0.35, 0.5 },
  brass = { 7, 0.75, 0.55, 0.25, 0, 0.3 },
  wood = { 8, 0.45, 0.30, 0.18, 0, 0.85 },
  dark = { 9, 0.12, 0.12, 0.14, 0, 0.6 },
  crystal = { 10, 0.70, 0.85, 1.00, 0, 0.1 },
  liquid = { 11, 0.20, 0.80, 0.90, 0.4, 0.05 },
  white = { 12, 1.00, 1.00, 1.00, 0, 0.5 }, -- glows only through sb.gfx.tint
}

-- Palette index by name, for sb.gfx calls.
function P.index(name) return assert(P[name], "unknown material " .. tostring(name))[1] end

-- Uploads every material to the renderer.
function P.apply()
  for _, m in pairs(P) do
    if type(m) == "table" then sb.gfx.palette(table.unpack(m)) end
  end
end

return P
