-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("default", "hacker-elite:mail-reader", "")
  host.test("replacement", "hacker-elite:mail-reader", "alternate-mail")
  return nil
end

local function route()
  assert(host.lookup("pane.mail") == "hacker-elite:mail-reader")
  assert(host.event("pane.mail", "action", "reply", 0, 0, false) == "reply")
  return nil
end

local function expect(action, current, sender, expected, state)
  state = state or host.open()
  local result = host.flags(state, action, current, sender)
  assert(host.command() == expected and host.argument() == "")
  assert(result == (expected == "" and "" or state))
end

local function default()
  host.expect_call("named_fields")
  local state = host.open_with_hosts()
  assert(state == "reading")
  expect("close", true, false, "close", state)
  expect("reply", true, true, "reply", state)
  expect("reply", true, false, "missing-sender", state)
  expect("delete", true, false, "delete", state)
  expect("poll", true, true, "", state)
  for _, action in ipairs({ "poll", "reply", "delete" }) do
    expect(action, false, true, "close", state)
  end
  return nil
end

local function replacement()
  expect("delete", true, true, "")
  expect("quote", true, true, "reply")
  expect("back", true, true, "close")
  return nil
end

return { cases = cases, route = route, default = default, replacement = replacement }
