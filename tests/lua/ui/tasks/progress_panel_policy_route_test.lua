-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:progress-panel-policy-route", "")
  return nil
end

local function routes()
  for _, program in ipairs({"LAN_Scan", "LAN_Probe", "LAN_Spoof", "LAN_Force"}) do
    assert(host.layout("handle", program) == "hacker-elite:lan-tool-progress")
  end
  for _, program in ipairs({"Proxy_Disable", "Firewall_Disable"}) do
    assert(host.layout("handle", program) == "hacker-elite:security-disable-progress")
  end
  assert(host.layout("handle", "Decypher") == "hacker-elite:decypher-progress")
  return nil
end

return { cases = cases, routes = routes }
