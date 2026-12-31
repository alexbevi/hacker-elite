-- SPDX-License-Identifier: GPL-3.0-or-later

local function eligible(owner, expanded_map, gateway_layout)
  if owner == "hud.header" then return not expanded_map end
  if owner == "compact-map" then return not expanded_map and not gateway_layout end
  return true
end

return {eligible = eligible}
