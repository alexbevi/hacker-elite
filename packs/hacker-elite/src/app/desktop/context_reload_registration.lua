-- SPDX-License-Identifier: GPL-3.0-or-later
local targets = {
  layers = "layers",
  task = "task",
  launcher = "launcher",
  gateway = "gateway",
  pane = "pane",
  ["expanded-map"] = "expanded-map",
  ["lan-overlay"] = "lan-overlay",
  page = "page",
}
local inspection = {["agent-status"] = true, ["gateway-hardware"] = true}

local function resolve(owner, _, snapshot)
  if owner == "pane" and inspection[snapshot] then return "inspection" end
  return targets[owner] or ""
end

return {resolve = resolve}
