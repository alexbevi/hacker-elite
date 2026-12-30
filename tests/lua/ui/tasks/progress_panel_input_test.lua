-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:progress-panel-input", "")
  return nil
end

local function expect(program, command)
  host.expect_strings("on_release", "primary", command)
  host.expect_strings("on_release", "close", "close")
  assert(host.layout("compose", program) == "input")
end

local function routes()
  for _, program in ipairs({"Proxy_Disable", "Firewall_Disable", "LAN_Scan"}) do
    expect(program, "start")
  end
  for _, program in ipairs({"LAN_Probe", "LAN_Spoof", "LAN_Force", "Decypher"}) do
    expect(program, "select")
  end
  return nil
end

return {cases = cases, routes = routes}
