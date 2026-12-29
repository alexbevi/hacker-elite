-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.opening-sweep"
  host.test("mail_then_events", target, "")
  host.test("no_mail", target, "")
  host.test("disconnected_mail_then_events", "hacker-elite:world.disconnected-sweep", "")
  host.test("disconnected_no_mail", "hacker-elite:world.disconnected-sweep", "")
  host.test("idle_dispatch", "hacker-elite:world.disconnected-sweep", "")
  host.test("recipient_queue_dispatch", "hacker-elite:world.disconnected-sweep", "")
  host.test("recipient_rules_inactive", "hacker-elite:world.disconnected-sweep", "")
  host.test("due_dispatch", "hacker-elite:world.disconnected-sweep", "")
  host.test("legacy_schedule_dispatch", "hacker-elite:world.disconnected-sweep", "")
  host.test("before_player", "hacker-elite:world.connected-sweep", "")
  host.test("empty_before_player", "hacker-elite:world.connected-sweep", "")
  host.test("after_player", "hacker-elite:world.connected-sweep", "")
  host.test("after_player_remaining", "hacker-elite:world.connected-sweep", "")
  host.test("after_player_fresh", "hacker-elite:world.connected-sweep", "")
  host.test("after_player_empty", "hacker-elite:world.connected-sweep", "")
  local prepare = "hacker-elite:world.connected-preparation"
  local admission = "hacker-elite:world.connected-admission"
  host.test("connected_admission", admission, "")
  host.test("connected_admission_without_queue", admission, "")
  host.test("connected_admission_queue", admission, "")
  host.test("connected_activity_then_mail", prepare, "")
  host.test("activity_disconnects_player", prepare, "")
  host.test("connected_mail_only", prepare, "")
  host.test("connected_no_actor_world", prepare, "")
  host.test("connected_empty_recipient_queue", prepare, "")
  host.test("disconnected_admission", "hacker-elite:world.disconnected-admission", "")
  host.test("disconnected_admission_facts", "hacker-elite:world.disconnected-admission", "")
  host.test("disconnected_admit_tick", "hacker-elite:world.disconnected-admission", "")
  return nil
end

local function expect_activity_and_mail(has_mail)
  host.expect_call("computer_activity")
  host.expect_boolean_result("has_recipient_mail", has_mail)
  if has_mail then host.expect_call("deliver_recipient_mail") end
end

local function expect_candidate_dispatch(has_mail)
  expect_activity_and_mail(has_mail)
  host.expect_boolean_result("full_snapshot_requested", false)
  host.expect_boolean_result("world_candidate_present", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function mail_then_events()
  return expect_candidate_dispatch(true)
end

local function no_mail()
  return expect_candidate_dispatch(false)
end

local function snapshot_dispatch()
  expect_activity_and_mail(false)
  host.expect_boolean_result("full_snapshot_requested", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function expect_without_candidate(schedule_available)
  expect_activity_and_mail(false)
  host.expect_boolean_result("full_snapshot_requested", false)
  host.expect_boolean_result("world_candidate_present", false)
  host.expect_boolean_result("world_schedule_available", schedule_available)
end

local function idle_dispatch()
  expect_without_candidate(true)
  host.expect_boolean_result("has_due_events", false)
  host.expect_boolean_result("has_recipient_mail", false)
  host.sweep()
  return nil
end

local function expect_recipient_facts(state_available, queue_nonempty, rules_active)
  host.expect_boolean_result("recipient_state_available", state_available)
  host.expect_boolean_result("recipient_queue_nonempty", queue_nonempty)
  host.expect_boolean_result("recipient_rules_active", rules_active)
end

local function recipient_queue_dispatch()
  host.expect_call("computer_activity")
  expect_recipient_facts(true, true, true)
  host.expect_call("deliver_recipient_mail")
  host.expect_boolean_result("full_snapshot_requested", false)
  host.expect_boolean_result("world_candidate_present", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function recipient_rules_inactive()
  host.expect_call("computer_activity")
  expect_recipient_facts(true, false, false)
  host.expect_call("deliver_recipient_mail")
  host.expect_boolean_result("full_snapshot_requested", false)
  host.expect_boolean_result("world_candidate_present", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function due_dispatch()
  expect_without_candidate(true)
  host.expect_boolean_result("has_due_events", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function legacy_schedule_dispatch()
  expect_without_candidate(false)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function after_player()
  expect_activity_and_mail(true)
  host.expect_boolean_result("dispatch_needs_candidate", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function before_player()
  host.stub_boolean("has_recipient_mail", true)
  host.expect_call("deliver_recipient_mail")
  host.before_player()
  return nil
end

local function empty_before_player()
  host.stub_boolean("has_recipient_mail", false)
  host.before_player()
  return nil
end

local function expect_connected_delivery(order_captured, delivery)
  host.expect_call("computer_activity")
  expect_recipient_facts(true, true, true)
  host.expect_boolean_result("recipient_order_captured", order_captured)
  host.expect_call(delivery)
  host.expect_boolean_result("full_snapshot_requested", false)
  host.expect_boolean_result("world_candidate_present", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function after_player_remaining()
  return expect_connected_delivery(true, "deliver_remaining_recipient_mail")
end

local function after_player_fresh()
  return expect_connected_delivery(false, "deliver_fresh_recipient_mail")
end

local function after_player_empty()
  host.expect_call("computer_activity")
  expect_recipient_facts(true, false, true)
  host.expect_boolean_result("full_snapshot_requested", false)
  host.expect_boolean_result("world_candidate_present", true)
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function expect_recipient_readiness(actor_world, pending)
  host.expect_boolean_result("connected", true)
  host.expect_boolean_result("actor_world_available", actor_world)
  if not actor_world then return end
  host.expect_boolean_result("recipient_queue_nonempty", pending)
  if pending then host.expect_call("deliver_recipient_mail") end
end

local function connected_activity_then_mail()
  host.expect_call("computer_activity")
  expect_recipient_readiness(true, true)
  host.prepare(true)
  return nil
end

local function activity_disconnects_player()
  host.expect_call("computer_activity")
  host.expect_boolean_result("connected", false)
  host.prepare(true)
  return nil
end

local function connected_mail_only()
  expect_recipient_readiness(true, true)
  host.prepare(false)
  return nil
end

local function connected_no_actor_world()
  expect_recipient_readiness(false)
  host.prepare(false)
  return nil
end

local function connected_empty_recipient_queue()
  expect_recipient_readiness(true, false)
  host.prepare(false)
  return nil
end

local function connected_admission()
  assert(not host.admit(false, false, false))
  assert(host.admit(true, false, false))
  assert(host.admit(false, true, false))
  assert(host.admit(false, false, true))
  return nil
end

local function connected_admission_without_queue()
  assert(host.admit_facts(true, false, true))
  assert(host.admit_facts(false, true, true))
  assert(not host.admit_facts(false, false, false))
  return nil
end

local function connected_admission_queue()
  host.expect_boolean_result("recipient_queue_nonempty", false)
  assert(not host.admit_facts(false, false, true))
  host.expect_boolean_result("recipient_queue_nonempty", true)
  assert(host.admit_facts(false, false, true))
  return nil
end

local function disconnected_admission()
  assert(not host.admit(false, false, false, false))
  assert(host.admit(true, false, false, false))
  assert(host.admit(false, true, false, false))
  assert(host.admit(false, false, true, false))
  assert(host.admit(false, false, false, true))
  return nil
end

local function disconnected_admission_facts()
  assert(not host.admit_facts(false, false, false, false, false, true))
  assert(host.admit_facts(true, false, false, false, false, true))
  assert(host.admit_facts(false, true, false, false, false, true))
  assert(host.admit_facts(false, false, true, false, false, true))
  assert(host.admit_facts(false, false, false, true, false, true))
  assert(host.admit_facts(false, false, false, false, true, true))
  assert(host.admit_facts(false, false, false, false, false, false))
  return nil
end

local function disconnected_admit_tick()
  assert(not host.admit_tick(false, false, false, false, true, true, false, true))
  assert(host.admit_tick(false, false, false, false, true, true, true, true))
  assert(host.admit_tick(false, false, false, false, true, false, false, true))
  assert(host.admit_tick(false, false, false, false, true, true, false, false))
  return nil
end

return {
  cases = cases,
  mail_then_events = mail_then_events,
  no_mail = no_mail,
  disconnected_mail_then_events = mail_then_events,
  disconnected_no_mail = snapshot_dispatch,
  idle_dispatch = idle_dispatch,
  recipient_queue_dispatch = recipient_queue_dispatch,
  recipient_rules_inactive = recipient_rules_inactive,
  due_dispatch = due_dispatch,
  legacy_schedule_dispatch = legacy_schedule_dispatch,
  before_player = before_player,
  empty_before_player = empty_before_player,
  after_player = after_player,
  after_player_remaining = after_player_remaining,
  after_player_fresh = after_player_fresh,
  after_player_empty = after_player_empty,
  connected_admission = connected_admission,
  connected_admission_without_queue = connected_admission_without_queue,
  connected_admission_queue = connected_admission_queue,
  connected_activity_then_mail = connected_activity_then_mail,
  activity_disconnects_player = activity_disconnects_player,
  connected_mail_only = connected_mail_only,
  connected_no_actor_world = connected_no_actor_world,
  connected_empty_recipient_queue = connected_empty_recipient_queue,
  disconnected_admission = disconnected_admission,
  disconnected_admission_facts = disconnected_admission_facts,
  disconnected_admit_tick = disconnected_admit_tick,
}
