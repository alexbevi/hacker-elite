-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(gateway_layout)
  local sources = "desktop tasks remote-page notifications launcher"
  if not gateway_layout then sources = sources .. " expanded-map" end
  return sources .. " dialler"
end

return {order = order}
