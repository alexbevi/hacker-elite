-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.opening-sweep"
  host.test("mail_then_events", target, "")
  host.test("no_mail", target, "")
  host.test("disconnected_mail_then_events", "hacker-elite:world.disconnected-sweep", "")
  host.test("disconnected_no_mail", "hacker-elite:world.disconnected-sweep", "")
  host.test("idle_dispatch", "hacker-elite:world.disconnected-sweep", "")
  host.test("due_dispatch", "hacker-elite:world.disconnected-sweep", "")
  host.test("before_player", "hacker-elite:world.connected-sweep", "")
  host.test("empty_before_player", "hacker-elite:world.connected-sweep", "")
  host.test("after_player", "hacker-elite:world.connected-sweep", "")
  local prepare = "hacker-elite:world.connected-preparation"
  host.test("connected_admission", "hacker-elite:world.connected-admission", "")
  host.test("connected_activity_then_mail", prepare, "")
  host.test("activity_disconnects_player", prepare, "")
  host.test("connected_mail_only", prepare, "")
  host.test("disconnected_admission", "hacker-elite:world.disconnected-admission", "")
  return nil
end

local function expect_sweep(has_mail, candidate, due_events)
  host.stub_boolean("has_recipient_mail", has_mail)
  host.stub_boolean("dispatch_needs_candidate", candidate)
  host.stub_boolean("has_due_events", due_events)
  host.expect_call("computer_activity")
  if has_mail then
    host.expect_call("deliver_recipient_mail")
  end
  if has_mail or candidate or due_events then
    host.expect_call("dispatch_due_events")
  end
  host.sweep()
  return nil
end

local function mail_then_events()
  return expect_sweep(true, false, false)
end

local function no_mail()
  return expect_sweep(false, true, false)
end

local function idle_dispatch()
  return expect_sweep(false, false, false)
end

local function due_dispatch()
  return expect_sweep(false, false, true)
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

local function connected_activity_then_mail()
  host.stub_boolean("connected", true)
  host.stub_boolean("has_recipient_mail", true)
  host.expect_call("computer_activity")
  host.expect_call("deliver_recipient_mail")
  host.prepare(true)
  return nil
end

local function activity_disconnects_player()
  host.stub_boolean("connected", false)
  host.expect_call("computer_activity")
  host.prepare(true)
  return nil
end

local function connected_mail_only()
  host.stub_boolean("connected", true)
  host.stub_boolean("has_recipient_mail", true)
  host.expect_call("deliver_recipient_mail")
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

local function disconnected_admission()
  assert(not host.admit(false, false, false, false))
  assert(host.admit(true, false, false, false))
  assert(host.admit(false, true, false, false))
  assert(host.admit(false, false, true, false))
  assert(host.admit(false, false, false, true))
  return nil
end

return {
  cases = cases,
  mail_then_events = mail_then_events,
  no_mail = no_mail,
  disconnected_mail_then_events = mail_then_events,
  disconnected_no_mail = no_mail,
  idle_dispatch = idle_dispatch,
  due_dispatch = due_dispatch,
  before_player = before_player,
  empty_before_player = empty_before_player,
  after_player = mail_then_events,
  connected_admission = connected_admission,
  connected_activity_then_mail = connected_activity_then_mail,
  activity_disconnects_player = activity_disconnects_player,
  connected_mail_only = connected_mail_only,
  disconnected_admission = disconnected_admission,
}
