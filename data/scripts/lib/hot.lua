-- Hot reload: re-requires watched modules whose source file changed on disk.
-- A module that fails to load keeps its previous version running.
local hot = { modules = {}, interval = 0.5, timer = 0 }

local function path(name) return "scripts/" .. name:gsub("%.", "/") .. ".lua" end

function hot.watch(name, on_reload)
  hot.modules[name] = { mtime = sb.mtime(path(name)), on_reload = on_reload }
  return require(name)
end

function hot.check()
  local reloaded = {}
  for name, m in pairs(hot.modules) do
    local t = sb.mtime(path(name))
    if t ~= m.mtime then
      m.mtime = t
      local old = package.loaded[name]
      package.loaded[name] = nil
      local ok, mod = pcall(require, name)
      if ok then
        m.error = nil
        if m.on_reload then m.on_reload(mod) end
        reloaded[#reloaded + 1] = name
      else
        package.loaded[name] = old
        m.error = tostring(mod)
        sb.log("reload of " .. name .. " failed: " .. m.error)
      end
    end
  end
  return reloaded
end

function hot.update(dt)
  hot.timer = hot.timer + dt
  if hot.timer < hot.interval then return {} end
  hot.timer = 0
  return hot.check()
end

return hot
