-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(state, address, initial, count, selected, changed, frequency, status)
  if initial then host.field("partial", 86, 225, 300, 26, "clipped-body") end
  assert(status ~= "miss", "Missing reply caption")
  host.caption("partial", "hacker-elite:public-service.lan-router.radio." .. status, "", 0)
  return "form"
end

return {open = function() return "invalid" end, compose = compose, handle = function() return "" end}
