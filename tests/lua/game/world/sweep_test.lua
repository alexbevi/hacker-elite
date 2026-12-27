-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.opening-sweep"
  host.test("mail_then_events", target, "")
  host.test("no_mail", target, "")
  host.test("disconnected_mail_then_events", "hacker-elite:world.disconnected-sweep", "")
  host.test("disconnected_no_mail", "hacker-elite:world.disconnected-sweep", "")
  return nil
end

local function expect_sweep(has_mail)
  host.stub_boolean("has_recipient_mail", has_mail)
  host.expect_call("computer_activity")
  if has_mail then
    host.expect_call("deliver_recipient_mail")
  end
  host.expect_call("dispatch_due_events")
  host.sweep()
  return nil
end

local function mail_then_events()
  return expect_sweep(true)
end

local function no_mail()
  return expect_sweep(false)
end

return {
  cases = cases,
  mail_then_events = mail_then_events,
  no_mail = no_mail,
  disconnected_mail_then_events = mail_then_events,
  disconnected_no_mail = no_mail,
}
