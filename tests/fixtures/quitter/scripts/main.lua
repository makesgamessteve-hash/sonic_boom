-- Asks the engine to quit with a failure code on the first update.
return { update = function() sb.quit(3) end }
