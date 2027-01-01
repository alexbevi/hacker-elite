-- SPDX-License-Identifier: GPL-3.0-or-later
local target = "hacker-elite:hud-notifications"

local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("layout", target, "")
  host.test("toggle", target, "")
  host.test("mail_tooltip", target, "")
  host.test("mission_tooltip", target, "")
  host.test("replacement", target, "compact-notices")
  return nil
end

local function route()
  assert(host.lookup("hud.notifications") == target)
  assert(host.event("hud.notifications", "key", "Return", 0, 0, false) == "")
  assert(host.event("hud.notifications", "action", "mission", 0, 0, false) == "mission")
  return nil
end

local function layout()
  local state = host.open()
  host.expect_image("image", "hud_message ", "hud/email.tif", "hud/email_h.tif", "hud/email_c.tif",
    222, 439, 24, 24, 85, "message", "hacker-elite:hud.notification.message.tooltip")
  host.expect_flow_from("flow_from", 610, -30, 1000, 0, "script", "")
  host.expect_string_integer("sound", "newmail.wav", 25)
  host.expect_image("image", "hud_mission ", "hud/mission.tif", "hud/mission_h.tif", "hud/mission_c.tif",
    222, 439, 24, 24, 85, "mission", "hacker-elite:hud.notification.mission.tooltip")
  host.expect_flow_from("flow_from", 610, -30, 1000, 300, "script", "message")
  host.expect_string_integer("sound", "newmail.wav", 25)
  host.expect_strings("action_error", "hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  assert(host.viewport("compose", state, 640, 480) == "form")
  return nil
end

local function toggle()
  local state = host.open()
  for _, action in ipairs({ "message", "mission" }) do
    assert(host.handle(state, action, false) == state and host.command() == "open" and host.argument() == action)
    assert(host.handle(state, action, true) == state and host.command() == "close" and host.argument() == "close")
  end
  assert(host.handle(state, "unknown", true) == "" and host.command() == "")
  return nil
end

local function mail_tooltip()
  host.stub_string("value", "subject", "Account news")
  host.stub_string("value", "sender", "Bank")
  host.expect_strings("string_arg", "subject", "Account news")
  host.expect_strings("string_arg", "sender", "Bank")
  host.stub_string("format", "hacker-elite:hud.notification.message.hover", "Bank: Account news")
  assert(host.viewport_with_kind("compose", host.open(), 640, 480, "message") == "Bank: Account news")
  return nil
end

local function mission_tooltip()
  host.stub_string("value", "description", "Deliver the file")
  assert(host.viewport_with_kind("compose", host.open(), 640, 480, "mission") == "Deliver the file")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "message", false) == state and host.command() == "")
  assert(host.handle(state, "mission", true) == state and host.command() == "open")
  return nil
end

return {
  cases = cases, route = route, layout = layout, toggle = toggle,
  mail_tooltip = mail_tooltip, mission_tooltip = mission_tooltip, replacement = replacement,
}
