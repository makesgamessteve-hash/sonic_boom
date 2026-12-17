-- Boots the real game headless and checks the first frames render the clear color.
local T = require("test")

T.test("game boots and clears the screen", function()
  T.frames(2)
  local r, g, b = sb.gfx.read_pixel(4, 4)
  T.near(r, 13, 2, "red")   -- 0.05 * 255
  T.near(g, 5, 2, "green")
  T.near(b, 20, 2, "blue")
  T.ok(sb.frame() >= 2)
  T.ok(sb.headless())
end)

T.test("data files are readable and unsafe paths are rejected", function()
  T.ok(sb.read("scripts/main.lua"):find("M.init"))
  T.ok(sb.exists("scripts/main.lua"))
  T.ok(not sb.exists("../CMakeLists.txt"))
  local data, err = sb.read("nope.txt")
  T.eq(data, nil)
  T.ok(err:find("nope.txt"))
  T.ok(type(sb.time()) == "number")
end)

T.test("sandbox removes dangerous functions", function()
  T.eq(io, nil); T.eq(os.execute, nil); T.eq(dofile, nil)
end)

return T.run()
