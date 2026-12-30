-- SPDX-License-Identifier: GPL-3.0-or-later

local sensitive_nodes = {
  ["main-server"] = true,
  ["log-server"] = true,
  ["file-server"] = true,
}

local function run(node_kind, previous_phase, highlighted)
  local awake = previous_phase ~= "dormant"
  local alarm = awake and not highlighted
  local highlight = awake and host.owns_upgrade("HUD_LANView")
  host.stage_alert(sensitive_nodes[node_kind] == true, alarm, highlight)
  return nil
end

return { run = run }
