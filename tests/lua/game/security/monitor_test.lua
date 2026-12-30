-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("decypher", "hacker-elite:tasks.decypher-monitor", "")
  host.test("high_security", "hacker-elite:world.high-security-monitor", "")
  return nil
end

local function expect_monitor(systems, trace)
  host.expect_count("system_count", #systems)
  for index, system in ipairs(systems) do
    host.stub_index_integer("system_type", index - 1, system.type)
    host.stub_index_flag("system_enabled", index - 1, system.enabled)
    host.stub_index_flag("system_bypassed", index - 1, system.bypassed)
  end
  assert(host.active() == trace)
end

local function monitor_eligibility()
  host.fresh_invocations()
  local active = {type = 4, enabled = true, bypassed = false}
  local disabled = {type = 4, enabled = false, bypassed = false}
  local bypassed = {type = 4, enabled = true, bypassed = true}
  local other = {type = 2, enabled = true, bypassed = false}
  expect_monitor({}, false)
  expect_monitor({other, disabled, bypassed}, false)
  expect_monitor({other, disabled, active}, true)
  return nil
end

return {cases = cases, decypher = monitor_eligibility, high_security = monitor_eligibility}
