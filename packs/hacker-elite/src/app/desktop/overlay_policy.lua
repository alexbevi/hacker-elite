-- SPDX-License-Identifier: GPL-3.0-or-later

local groups = {
  navigation = "gateway-layout launcher dialler",
  ["launcher-requests"] = "launcher dialler",
  gateway = "gateway-layout launcher",
  tasks = "task-windows",
  expanded = "local-pane launcher dialler",
  compact = "dialler",
}

local function order(phase)
  return assert(groups[phase])
end

local function event_order(event, launcher, gateway_layout, expanded_map, map_changed)
  if event == "launcher-requests" then
    return launcher and "launcher-requests" or ""
  end
  if event == "gateway" or event == "tasks" then
    return event
  end

  local navigation = event == "navigation"
  local phases = {}
  if navigation then
    phases[#phases + 1] = "navigation"
  end
  if map_changed and not gateway_layout and (navigation or launcher) then
    phases[#phases + 1] = expanded_map and "expanded" or "compact"
  end
  return table.concat(phases, " ")
end

return {order = order, event = event_order}
