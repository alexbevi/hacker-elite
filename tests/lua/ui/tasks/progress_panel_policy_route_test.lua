-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:progress-panel-policy-route", "")
  host.test("effects", "hacker-elite:progress-panel-effects", "")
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

local function effects()
  for _, kind in ipairs({"lan-scan", "lan-probe", "lan-spoof", "lan-force"}) do
    assert(host.view_decision(kind) == "motion sound")
  end
  for _, kind in ipairs({"proxy-disable", "firewall-disable"}) do
    assert(host.view_decision(kind) == "extended require-width")
  end
  assert(host.view_decision("decypher") == "extended motion")
  return nil
end

return { cases = cases, routes = routes, effects = effects }
