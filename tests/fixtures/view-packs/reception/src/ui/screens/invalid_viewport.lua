-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
  host.text("unknown", "hacker-elite:public-service.lan-router.view.unknown", "center", 0, 0, 85, 27, "", "")
  host.region("overview", 48, 75, 415, 386, "", "")
  host.region("fitted", 61, 125, 388, 238, "", "")
  host.region("full", 48, 75, 415, 417, "", "")
  host.region("viewport", 100, 125, 403, 243, "", "")
  return "form"
end

return {open = function() return "map" end, handle = function() return "" end, compose = compose}
