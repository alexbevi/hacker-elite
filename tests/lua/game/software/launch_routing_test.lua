-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("fallback_to_gateway_drivers", "hacker-elite:software.launch-routing", "")
  host.test("unavailable_ends_selection", "hacker-elite:software.launch-routing", "")
  host.test("delegated_lan_result_requires_view", "hacker-elite:software.launch-routing", "")
  host.test("legacy_lan_admission", "hacker-elite:software.launch-compatibility", "")
  return nil
end

local function fallback_to_gateway_drivers()
  host.stub_string("select_provider", "hacker-elite:software.password-tools", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.security-disablers", "legacy")
  host.stub_flag("has_gateway_upgrade", "HUD_LANView", true)
  host.stub_string("select_provider", "hacker-elite:software.lan-tools", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.tutorial", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.challenge-tools", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.log-tools", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.campaign-programs", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.gateway-drivers", "motion-sensor")
  assert(host.select("Motion_Sensor", 1.0, 2) == "motion-sensor")
  return nil
end

local function unavailable_ends_selection()
  host.stub_string("select_provider", "hacker-elite:software.password-tools", "legacy")
  host.stub_string("select_provider", "hacker-elite:software.security-disablers", "legacy")
  host.stub_flag("has_gateway_upgrade", "HUD_LANView", false)
  host.stub_string("select_provider", "hacker-elite:software.tutorial", "unavailable")
  assert(host.select("Tutorial", 1.0, 10) == "unavailable")
  return nil
end

local function delegated_lan_result_requires_view()
  host.stub_string("select_provider", "hacker-elite:software.password-tools", "lan-force")
  host.stub_flag("has_gateway_upgrade", "HUD_LANView", false)
  assert(host.select("Fixture_LAN", 1.0, 6) == "unavailable")
  return nil
end

local function legacy_lan_admission()
  host.stub_flag("has_gateway_upgrade", "HUD_LANView", false)
  for _, capability in ipairs({"lan-scan", "lan-probe", "lan-spoof", "lan-force"}) do
    assert(host.admit(capability) == "unavailable")
  end
  assert(host.admit("motion-sensor") == "motion-sensor")
  return nil
end

return {
  cases = cases,
  fallback_to_gateway_drivers = fallback_to_gateway_drivers,
  unavailable_ends_selection = unavailable_ends_selection,
  delegated_lan_result_requires_view = delegated_lan_result_requires_view,
  legacy_lan_admission = legacy_lan_admission,
}
