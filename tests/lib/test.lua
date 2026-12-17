-- Minimal test runner for Lua and game tests. Runs inside the engine via --run.
-- Test bodies may call T.frames(n) to let the game run n frames.
local T = {}
local cases = {}

function T.test(name, fn) cases[#cases + 1] = { name = name, fn = fn } end

local function fail(msg, level) error(msg, (level or 1) + 2) end

function T.ok(v, msg) if not v then fail(msg or "expected truthy value") end end
function T.eq(a, b, msg)
  if a ~= b then fail(string.format("%s: expected %s, got %s", msg or "eq", tostring(b), tostring(a))) end
end
function T.near(a, b, eps, msg)
  if math.abs(a - b) > (eps or 1e-6) then
    fail(string.format("%s: expected %s +- %s, got %s", msg or "near", tostring(b), tostring(eps), tostring(a)))
  end
end
function T.errors(fn, pattern)
  local ok, err = pcall(fn)
  if ok then fail("expected an error") end
  if pattern and not tostring(err):find(pattern) then fail("error '" .. tostring(err) .. "' does not match " .. pattern) end
end

function T.frames(n) for _ = 1, (n or 1) do coroutine.yield() end end

function T.run()
  local failed = 0
  for _, c in ipairs(cases) do
    local ok, err = xpcall(c.fn, debug.traceback)
    print((ok and "PASS " or "FAIL ") .. c.name .. (ok and "" or ("\n  " .. tostring(err))))
    if not ok then failed = failed + 1 end
  end
  print(string.format("%d/%d passed", #cases - failed, #cases))
  cases = {}
  return failed == 0
end

return T
