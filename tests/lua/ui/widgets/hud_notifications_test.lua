-- SPDX-License-Identifier: GPL-3.0-or-later
local target = "hacker-elite:hud-notifications"

local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("layout", target, "")
  host.test("toggle", target, "")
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
  host.expect_flow("flow", 610, -30, 1000, 0, "hacker-elite:hud.notification.message.hover")
  host.expect_string_integer("sound", "newmail.wav", 25)
  host.expect_image("image", "hud_mission ", "hud/mission.tif", "hud/mission_h.tif", "hud/mission_c.tif",
    222, 439, 24, 24, 85, "mission", "hacker-elite:hud.notification.mission.tooltip")
  host.expect_flow("flow", 610, -30, 1000, 300, "description")
  host.expect_string_integer("sound", "newmail.wav", 25)
  assert(host.viewport("compose", state, 640, 480) == "form")
  return nil
end

local function toggle()
  local state = host.open()
  for _, action in ipairs({ "message", "mission" }) do
    assert(host.handle(state, action, false) == state and host.command() == "open" and host.argument() == "")
    assert(host.handle(state, action, true) == state and host.command() == "close" and host.argument() == "")
  end
  assert(host.handle(state, "unknown", true) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "message", false) == state and host.command() == "")
  assert(host.handle(state, "mission", true) == state and host.command() == "open")
  return nil
end

return { cases = cases, route = route, layout = layout, toggle = toggle, replacement = replacement }
