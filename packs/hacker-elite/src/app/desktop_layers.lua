-- SPDX-License-Identifier: GPL-3.0-or-later

local layers = table.concat({
  "button-flash", "compact-map", "toolbar", "header", "cpu", "quicksaves", "notices",
  "remote-page", "lan-navigation", "lan-toolbar", "expanded-map", "local-pane",
  "gateway-layout", "launcher", "dialler", "task-windows", "simulation", "tooltips", "messages",
}, " ")

local function order()
  return layers
end

return {order = order}
