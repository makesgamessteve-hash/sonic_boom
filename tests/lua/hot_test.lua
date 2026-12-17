local T = require("test")
local hot = require("lib.hot")

-- Fake file system: module sources and mtimes the test can change.
local files = { ["scripts/hotmod.lua"] = { t = 1, src = "return { v = 1 }" } }
local real_mtime = sb.mtime
sb.mtime = function(p) return files[p] and files[p].t or -1 end
package.preload["hotmod"] = nil
table.insert(package.searchers, 1, function(name)
  local f = files["scripts/" .. name .. ".lua"]
  if not f then return nil end
  return assert(load(f.src, "=" .. name))
end)

T.test("watch returns the module", function()
  local reloaded_with
  local m = hot.watch("hotmod", function(mod) reloaded_with = mod end)
  T.eq(m.v, 1)
  T.eq(#hot.check(), 0, "nothing changed")
  files["scripts/hotmod.lua"] = { t = 2, src = "return { v = 2 }" }
  local list = hot.check()
  T.eq(list[1], "hotmod")
  T.eq(reloaded_with.v, 2)
end)

T.test("broken reload keeps the old version", function()
  files["scripts/hotmod.lua"] = { t = 3, src = "return {" }
  T.eq(#hot.check(), 0)
  T.eq(require("hotmod").v, 2)
  T.ok(hot.modules.hotmod.error:find("hotmod"))
end)

T.test("update only checks every interval", function()
  files["scripts/hotmod.lua"] = { t = 4, src = "return { v = 4 }" }
  T.eq(#hot.update(0.1), 0)
  T.eq(#hot.update(0.5), 1)
  T.eq(require("hotmod").v, 4)
end)

T.test("watch without callback", function()
  files["scripts/other.lua"] = { t = 1, src = "return 7" }
  T.eq(hot.watch("other"), 7)
  files["scripts/other.lua"].t = 2
  T.eq(hot.check()[1], "other")
  sb.mtime = real_mtime
end)

return T.run()
