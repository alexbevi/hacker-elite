-- SPDX-License-Identifier: GPL-3.0-or-later

local snapshots = {
  ["gateway-hardware"] = "hardware",
  ["gateway-layout"] = "hardware",
  ["gateway-files"] = "memory",
  ["agent-status"] = "status",
  ["player-accounts"] = "finance",
  ["mail-draft"] = "composer",
}

local documents = {message = "mail", mission = "mission"}

local function classify(_, snapshot, document)
  return documents[document] or snapshots[snapshot] or "none"
end

return {classify = classify}
