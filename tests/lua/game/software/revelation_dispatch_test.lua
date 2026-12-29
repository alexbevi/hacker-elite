-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:tasks.revelation-dispatch"
  host.test("batch", target, "")
  host.test("failed_registration", target, "")
  host.test("terminal", target, "")
  return nil
end

local function batch()
  host.expect_boolean_result("start_next", true)
  host.expect_boolean_result("start_next", true)
  assert(host.dispatch(2, false) == nil)
  return nil
end

local function failed_registration()
  host.expect_boolean_result("start_next", true)
  host.expect_boolean_result("start_next", false)
  assert(host.dispatch(3, false) == nil)
  return nil
end

local function terminal()
  assert(host.dispatch(2, true) == nil)
  return nil
end

return {
  cases = cases,
  batch = batch,
  failed_registration = failed_registration,
  terminal = terminal,
}
