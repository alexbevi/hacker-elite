-- SPDX-License-Identifier: GPL-3.0-or-later

local function order()
  return nil
end

local function visible(gateway_layout, expanded_map, remote_kind, lan_navigation,
                       local_pane, launcher, dialler, task_windows)
  local layers = {"button-flash"}
  if not gateway_layout then table.insert(layers, "compact-map") end
  table.insert(layers, "toolbar")
  table.insert(layers, "header")
  table.insert(layers, "cpu")
  table.insert(layers, "quicksaves")
  table.insert(layers, "notices")
  if remote_kind == "page" then table.insert(layers, "remote-page") end
  if lan_navigation then table.insert(layers, "lan-navigation") end
  table.insert(layers, "lan-toolbar")
  if expanded_map then table.insert(layers, "expanded-map") end
  if local_pane then table.insert(layers, "local-pane") end
  if gateway_layout then table.insert(layers, "gateway-layout") end
  if launcher then table.insert(layers, "launcher") end
  if dialler then table.insert(layers, "dialler") end
  if task_windows then table.insert(layers, "task-windows") end
  if remote_kind == "simulation" then table.insert(layers, "simulation") end
  table.insert(layers, "tooltips")
  table.insert(layers, "messages")
  return table.concat(layers, " ")
end

return {order = order, visible = visible}
