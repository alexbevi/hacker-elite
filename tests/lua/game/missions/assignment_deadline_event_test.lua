-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.mission-deadline"
local legacy = "hacker-elite:missions.deadline-legacy-effects"
local scheduling = "hacker-elite:missions.assignment-scheduling"

local function cases()
  host.test("canonical_assignment_id", target, "")
  host.test("expire_once", target, "")
  host.test("retain_without_approval", target, "")
  host.test("missing_assignment", target, "")
  host.test("legacy_expire_once", legacy, "")
  host.test("legacy_retain_without_approval", legacy, "")
  host.test("schedule_authored_deadline", scheduling, "")
  host.test("skip_missing_deadline", scheduling, "")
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

local function legacy_expire_once()
  host.expect_boolean_result("expiry_allowed", true)
  host.expect_call("expire_assignment")
  host.run()
  return nil
end

local function legacy_retain_without_approval()
  host.expect_boolean_result("expiry_allowed", false)
  host.run()
  return nil
end

local function schedule_authored_deadline()
  host.expect_count("authored_deadline", 12345)
  host.expect_string_integer("queue_assignment_deadline", "mission-deadline", 12345)
  host.run()
  return nil
end

local function skip_missing_deadline()
  host.expect_count("authored_deadline", 0)
  host.run()
  return nil
end

return {
  cases = cases,
  canonical_assignment_id = canonical_assignment_id,
  expire_once = expire_once,
  retain_without_approval = retain_without_approval,
  missing_assignment = missing_assignment,
  legacy_expire_once = legacy_expire_once,
  legacy_retain_without_approval = legacy_retain_without_approval,
  schedule_authored_deadline = schedule_authored_deadline,
  skip_missing_deadline = skip_missing_deadline,
}
