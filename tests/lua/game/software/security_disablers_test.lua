-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("disabler_admission", "hacker-elite:software.security-disablers", "")
  return nil
end

local function disabler_admission()
  for _, version in ipairs({1.0, 1.5, 2.5}) do
    assert(host.select("Firewall_Disable", version) == "firewall-disable")
    assert(host.select("Proxy_Disable", version) == "proxy-disable")
  end
  assert(host.select("proxy_disable", 1.0) == "legacy")
  assert(host.select("LAN_Probe", 3.0) == "legacy")
  return nil
end

return {cases = cases, disabler_admission = disabler_admission}
