-- SPDX-License-Identifier: GPL-3.0-or-later

local programs = {
  ["lan-scan"] = "LAN_Scan",
  ["lan-probe"] = "LAN_Probe",
  ["lan-spoof"] = "LAN_Spoof",
  ["lan-force"] = "LAN_Force",
  ["proxy-disable"] = "Proxy_Disable",
  ["firewall-disable"] = "Firewall_Disable",
  decypher = "Decypher",
}

local function select_program(kind)
  return programs[kind] or ""
end

return {select = select_program}
