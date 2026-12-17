-- Must fail: checks that a failing test makes the process exit non-zero.
local T = require("test")
T.test("deliberate failure", function() T.eq(1, 2) end)
return T.run()
