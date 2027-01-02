-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("compose_reply", "hacker-elite:mission-details", "")
  host.test("default", "hacker-elite:mission-details", "")
  host.test("replacement", "hacker-elite:mission-details", "alternate-mission")
  return nil
end

local function route()
  assert(host.lookup("pane.mission") == "hacker-elite:mission-details")
  assert(host.event("pane.mission", "action", "abandon", 0, 0, false) == "abandon")
  return nil
end

local function expect(action, current, confirmed, command, state)
  state = state or host.open()
  local result = host.flags(state, action, current, confirmed)
  assert(host.command() == command and host.argument() == "")
  assert(result == (command == "" and "" or state))
end

local function default()
  host.expect_call("named_fields")
  host.expect_call("compose_reply")
  local state = host.open_with_hosts()
  assert(state == "details")
  expect("abandon", true, false, "alternate", state)
  expect("abandon", true, true, "abandon", state)
  for _, confirmed in ipairs({ false, true }) do
    expect("close", true, confirmed, "close", state)
    expect("reply", true, confirmed, "reply", state)
    expect("poll", true, confirmed, "", state)
    for _, action in ipairs({ "poll", "reply", "abandon" }) do
      expect(action, false, confirmed, "close", state)
    end
  end
  return nil
end

local function compose_reply()
  host.expect_strings("reply_prefill", "source", "mission")
  host.stub_string("field_text", "description", "Captured text")
  host.stub_string("format", "hacker-elite:desktop.mission.reply.subject", "Subject")
  host.stub_string("format", "hacker-elite:desktop.mission.reply.body", "Body")
  host.expect_strings("string_arg", "description", "Captured text")
  host.expect_strings("reply_text", "Subject", "Body")
  assert(host.step_text("compose", "details", "reply") == "reply")
  return nil
end

local function replacement()
  expect("abandon", true, true, "")
  expect("claim", true, false, "reply")
  expect("back", true, false, "close")
  expect("claim", false, false, "close")
  return nil
end

return { cases = cases, route = route, default = default, compose_reply = compose_reply, replacement = replacement }
