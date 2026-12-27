-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("driver_admission", "hacker-elite:software.gateway-drivers", "")
  return nil
end

local function driver_admission()
  for title, capability in pairs({Motion_Sensor = "motion-sensor", Gateway_Nuke = "self-destruct"}) do
    assert(host.select(title, 1.0, 2) == capability)
    assert(host.select(title, 1.5, 2) == "unavailable")
    assert(host.select(title, 1.0, 3) == "unavailable")
  end
  assert(host.select("motion_sensor", 1.0, 2) == "legacy")
  assert(host.select("IP_Probe", 1.0, 2) == "legacy")
  return nil
end

return {cases = cases, driver_admission = driver_admission}
