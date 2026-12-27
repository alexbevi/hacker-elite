-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("bypass_tool_admission", "hacker-elite:software.bypass-tools", "")
  return nil
end

local function bypass_tool_admission()
  assert(host.select("Proxy_Bypass", 1.0) == "proxy-bypass")
  assert(host.select("Firewall_Bypass", 5.0) == "firewall-bypass")
  assert(host.select("Monitor_Bypass", 2.5) == "monitor-bypass")
  assert(host.select("Monitor_bypass", 1.0) == "legacy")
  assert(host.select("Proxy_Disable", 2.0) == "legacy")
  return nil
end

return {cases = cases, bypass_tool_admission = bypass_tool_admission}
