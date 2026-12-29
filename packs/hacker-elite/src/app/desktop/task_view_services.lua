-- SPDX-License-Identifier: GPL-3.0-or-later

local phases = table.concat({
  "gateway-devices", "security-bypass", "file-tools", "voice-analyser",
  "ip-lookup", "agent-directory", "revelation-tracker", "task-panel",
  "decypher", "progress-tools", "password-breaker", "tutorial", "cpu", "stacking",
}, " ")

local function order()
  return phases
end

return {order = order}
