-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:security.device-toggle"
  host.test("proxy", target, "")
  host.test("monitor_coverage", target, "")
  host.test("system_observations", "hacker-elite:security.device-toggle-observations", "")
  return nil
end

local function proxy()
  assert(host.decide(1, true, false, true, false) == "denied")
  assert(host.decide(2, true, false, true, true) == "denied")
  assert(host.decide(4, false, false, true, false) == "denied")
  assert(host.decide(1, true, true, false, false) == "toggle")
  return nil
end

local function monitor_coverage()
  assert(host.decide(4, true, false, false, false) == "toggle")
  assert(host.decide(4, false, false, false, false) == "trace")
  assert(host.decide(4, false, true, false, false) == "toggle")
  assert(host.decide(4, true, false, false, true) == "trace")
  assert(host.decide(2, false, false, false, true) == "trace")
  assert(host.decide(2, false, false, false, false) == "toggle")
  return nil
end

local function expect_observations(slot, systems, proxy, other_monitor)
  host.expect_count("system_count", #systems)
  host.expect_count("system_count", #systems)
  for i, system in ipairs(systems) do
    host.stub_index_integer("system_type", i - 1, system[1])
    host.stub_index_flag("system_enabled", i - 1, system[2])
    host.stub_index_flag("system_bypassed", i - 1, system[3])
  end
  host.expect_flags("observed", proxy, other_monitor)
  assert(host.observe(slot) == nil)
end

local function system_observations()
  host.fresh_invocations()
  local proxy = {1, true, false}
  local monitor = {4, true, false}
  local bypassed = {4, true, true}
  local disabled = {4, false, false}
  expect_observations(0, {proxy, disabled}, true, false)
  expect_observations(0, {monitor, bypassed, disabled}, false, false)
  expect_observations(0, {monitor, disabled, monitor}, false, true)
  expect_observations(0, {disabled, proxy, monitor}, true, true)
  return nil
end

return {
  cases = cases, proxy = proxy, monitor_coverage = monitor_coverage, system_observations = system_observations,
}
