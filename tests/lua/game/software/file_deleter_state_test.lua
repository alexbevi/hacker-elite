-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  for _, name in ipairs({"start_and_reset", "missing_source", "work_in_progress", "erase_at_completion", "ineligible_pickup"}) do
    host.test(name, "hacker-elite:tasks.file-deleter-state", "")
  end
  return nil
end

local function start_and_reset()
  host.stub_boolean("pickup_eligible", true)
  host.expect_call("pickup")
  assert(host.tick("target", false, false, false, false) == "hold")
  assert(host.tick("target", true, true, true, true) == "start")
  host.expect_call("pickup")
  assert(host.tick("finished", true, false, true, false) == "reset")
  return nil
end

local function missing_source()
  assert(host.tick("deleting", true, false, false, true) == "retire")
  assert(host.tick("deleting", true, false, true, true) == "retire")
  assert(host.tick("deleting", true, true, true, false) == "retire")
  return nil
end

local function work_in_progress()
  host.stub_boolean("advance", false)
  assert(host.tick("deleting", true, true, true, true) == "hold")
  return nil
end

local function erase_at_completion()
  host.stub_boolean("advance", true)
  host.stub_boolean("pickup_eligible", true)
  host.expect_call("pickup")
  assert(host.tick("deleting", true, true, false, false) == "erase")
  return nil
end

local function ineligible_pickup()
  host.stub_boolean("advance", true)
  host.stub_boolean("pickup_eligible", false)
  assert(host.tick("target", false, false, false, false) == "hold")
  assert(host.tick("finished", true, false, true, false) == "reset")
  assert(host.tick("deleting", true, true, true, true) == "erase")
  return nil
end

return {
  cases = cases, start_and_reset = start_and_reset, missing_source = missing_source,
  work_in_progress = work_in_progress, erase_at_completion = erase_at_completion,
  ineligible_pickup = ineligible_pickup,
}
