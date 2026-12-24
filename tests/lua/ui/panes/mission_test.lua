-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("default", "hacker-elite:mission-details", "")
  host.test("replacement", "hacker-elite:mission-details", "alternate-mission")
  return nil
end

local function route()
  assert(host.lookup("pane.mission") == "hacker-elite:mission-details")
  assert(host.event("pane.mission", "action", "abandon", 0, 0, false) == "abandon")
  return nil
end

local function expect(action, current, confirmed, command)
  local state = host.open()
  local result = host.flags(state, action, current, confirmed)
  assert(host.command() == command and host.argument() == "")
  assert(result == (command == "" and "" or state))
end

local function default()
  expect("abandon", true, false, "alternate")
  expect("abandon", true, true, "abandon")
  for _, confirmed in ipairs({ false, true }) do
    expect("close", true, confirmed, "close")
    expect("reply", true, confirmed, "reply")
    expect("poll", true, confirmed, "")
    for _, action in ipairs({ "poll", "reply", "abandon" }) do
      expect(action, false, confirmed, "close")
    end
  end
  return nil
end

local function replacement()
  expect("abandon", true, true, "")
  expect("claim", true, false, "reply")
  expect("back", true, false, "close")
  expect("claim", false, false, "close")
  return nil
end

return { cases = cases, route = route, default = default, replacement = replacement }
