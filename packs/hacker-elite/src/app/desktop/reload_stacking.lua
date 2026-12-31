-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(launcher, gateway_layout, expanded_map)
  local phases = {"navigation"}
  if launcher then
    phases[#phases + 1] = "launcher-requests"
  end
  if not gateway_layout then
    phases[#phases + 1] = expanded_map and "expanded" or "compact"
  end
  phases[#phases + 1] = "tasks"
  return table.concat(phases, " ")
end

return {order = order}
