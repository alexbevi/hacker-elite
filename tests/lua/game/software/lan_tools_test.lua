-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("lan_tool_admission", "hacker-elite:software.lan-tools", "")
  return nil
end

local function lan_tool_admission()
  assert(host.select("LAN_Scan", 2.5) == "lan-scan")
  assert(host.select("LAN_Probe", 3.0) == "lan-probe")
  assert(host.select("LAN_Spoof", 2.0) == "lan-spoof")
  assert(host.select("LAN_Force", 1.0) == "lan-force")
  assert(host.select("lan_force", 1.0) == "legacy")
  assert(host.select("Tutorial", 1.0) == "legacy")
  return nil
end

return {cases = cases, lan_tool_admission = lan_tool_admission}
