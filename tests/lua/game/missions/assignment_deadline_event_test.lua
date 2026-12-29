-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.mission-deadline"

local function cases()
  host.test("canonical_assignment_id", target, "")
  host.test("expire_once", target, "")
  host.test("retain_without_approval", target, "")
  host.test("missing_assignment", target, "")
  return nil
end

local function canonical_assignment_id()
  assert(host.accepts("1"))
  assert(host.accepts("4294967295"))
  for _, payload in ipairs({ "", "0", "01", "+1", "-1", "4294967296", "1.0", "1e0", " 1", "1\0" }) do
    assert(not host.accepts(payload), payload)
  end
  return nil
end

local function expire_once()
  host.expect_boolean_result("assignment_present", true)
  host.stub_flag("select_assignment_expiry", "missions.deadline", true)
  host.expect_call("expire_assignment")
  host.dispatch("42", 100, 110)
  return nil
end

local function retain_without_approval()
  host.expect_boolean_result("assignment_present", true)
  host.stub_flag("select_assignment_expiry", "missions.deadline", false)
  host.dispatch("42", 100, 110)
  return nil
end

local function missing_assignment()
  host.expect_boolean_result("assignment_present", false)
  host.dispatch("42", 100, 110)
  return nil
end

return {
  cases = cases,
  canonical_assignment_id = canonical_assignment_id,
  expire_once = expire_once,
  retain_without_approval = retain_without_approval,
  missing_assignment = missing_assignment,
}
