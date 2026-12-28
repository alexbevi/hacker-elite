-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
  host.region("read", 40, 40, 160, 40, "appendix", "")
  host.region("broken", 40, 100, 200, 40, "broken", "")
  return "form"
end

local function handle(state, action)
  if action ~= "appendix" and action ~= "broken" then return "" end
  host.command("open", action)
  return state
end

return { open = function() return "report" end, compose = compose, handle = handle }
