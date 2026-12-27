-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  LAN_Scan = "lan-scan",
  LAN_Probe = "lan-probe",
  LAN_Spoof = "lan-spoof",
  LAN_Force = "lan-force",
}

local function select(title)
  return capabilities[title] or "legacy"
end

return {select = select}
