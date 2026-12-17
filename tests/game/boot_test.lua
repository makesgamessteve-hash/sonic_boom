-- Boots the real game headless and checks the first frames render the world.
local T = require("test")

T.test("game boots and renders the world, not the magenta error screen", function()
  T.frames(2)
  local r, g, b = sb.gfx.read_pixel(160, 4)
  T.ok(r + g + b > 150, "bright sky at the top of the screen")
  T.ok(not (r > 200 and g < 60 and b > 200), "not magenta")
  T.ok(sb.frame() >= 2)
  T.ok(sb.headless())
end)

T.test("data files are readable and unsafe paths are rejected", function()
  T.ok(sb.read("scripts/main.lua"):find("M.init"))
  T.ok(sb.exists("scripts/main.lua"))
  T.ok(sb.mtime("scripts/main.lua") > 0)
  T.ok(not sb.exists("../CMakeLists.txt"))
  local data, err = sb.read("nope.txt")
  T.eq(data, nil)
  T.ok(err:find("nope.txt"))
  T.ok(type(sb.time()) == "number")
end)

T.test("sandbox removes dangerous functions", function()
  T.eq(io, nil); T.eq(os.execute, nil); T.eq(dofile, nil)
end)

T.test("an error in main.update is logged and the game keeps running", function()
  local main = require("main")
  local old, calls = main.update, 0
  main.update = function() calls = calls + 1; error("deliberate update error") end
  local before = sb.frame()
  T.frames(3)
  main.update = old
  T.eq(calls, 3)
  T.ok(sb.frame() >= before + 3)
end)

return T.run()
