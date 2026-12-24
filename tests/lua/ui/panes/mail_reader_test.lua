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

local function expect(action, current, sender, expected)
  local state = host.open()
  local result = host.flags(state, action, current, sender)
  assert(host.command() == expected and host.argument() == "")
  assert(result == (expected == "" and "" or state))
end

local function default()
  expect("close", true, false, "close")
  expect("reply", true, true, "reply")
  expect("reply", true, false, "missing-sender")
  expect("delete", true, false, "delete")
  expect("poll", true, true, "")
  for _, action in ipairs({ "poll", "reply", "delete" }) do
    expect(action, false, true, "close")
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
