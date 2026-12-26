-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("ip_addressing", "hacker-elite:software.launch", "")
  return nil
end

local function ip_addressing()
  assert(host.select("IP_Lookup", 1.0) == "ip-lookup")
  assert(host.select("IP_Lookup", 2.5) == "ip-lookup")
  for _, version in ipairs({1.0, 2.0, 3.0}) do
    assert(host.select("IP_Probe", version) == "ip-probe")
  end
  for _, version in ipairs({0.5, 1.5, 3.5, 4.0}) do
    assert(host.select("IP_Probe", version) == "unavailable")
  end
  assert(host.select("ip_probe", 1.0) == "legacy")
  assert(host.select("Unrecognized", 1.0) == "legacy")
  return nil
end

return {cases = cases, ip_addressing = ip_addressing}
