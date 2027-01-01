-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("expire_directly", "hacker-elite:missions.fine-expiry-flow", "")
  host.test("expire_legacy", "hacker-elite:missions.fine-expiry-legacy-flow", "")
  host.test("expire_and_reschedule", "hacker-elite:events.mission-due-check", "")
  return nil
end

local function expect_effects()
  host.stub_integer("select_fine_expiry", "missions.fine-expiry", 2)
  for _ = 1, 2 do
    host.expect_string("select_fine_followup", "missions.fine-failure")
    host.expect_call("remove_expired_fine")
  end
end

local function expire_directly()
  expect_effects()
  host.run()
  return nil
end

local function expire_legacy()
  host.expect_count("prepare_fine_expiry", 2)
  for _ = 1, 2 do
    host.expect_call("schedule_fine_followup")
    host.expect_call("remove_expired_fine")
  end
  host.run()
  return nil
end

local function expire_and_reschedule()
  local deadline, successor = 100, 86500
  host.expect_string("apply_fine_expiry", "missions.fine-expiry-flow")
  host.stub_integer("event_deadline", "missions.fine-expiry", successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return {
  cases = cases,
  expire_directly = expire_directly,
  expire_legacy = expire_legacy,
  expire_and_reschedule = expire_and_reschedule,
}
