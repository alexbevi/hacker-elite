-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("replacement_route", "hacker-elite:entry", "alternate-arrival")
  host.test("actions", "hacker-elite:hud-header", "")
  host.test("replacement", "hacker-elite:hud-header", "compact-header")
  return nil
end

local function route()
  assert(host.lookup("hud.header") == "hacker-elite:hud-header")
  assert(host.event("hud.header", "key", "Return", 0, 0, false) == "")
  assert(host.event("hud.header", "action", "fast", 0, 0, false) == "fast")
  assert(host.event("hud.header", "restore", "0", 0, 0, false) == "dialog")
  for speed = 1, 4 do
    assert(host.event("hud.header", "restore", tostring(speed), 0, 0, false) == "")
  end
  return nil
end

local function replacement_route()
  assert(host.lookup("hud.header") == "hacker-elite:hud-header")
  assert(host.event("hud.header", "restore", "0", 0, 0, false) == "")
  return nil
end

local function check(state, action, responding, command, argument)
  assert(host.handle(state, action, responding) == state)
  assert(host.command() == command and host.argument() == argument)
end

local function actions()
  local state = host.open()
  check(state, "logoff", false, "logoff", "")
  check(state, "paused", false, "pause", "dialog")
  check(state, "normal", false, "speed", "1")
  check(state, "fast", false, "speed", "2")
  check(state, "veryfast", false, "speed", "3")
  check(state, "resume", true, "speed", "1")
  assert(host.handle(state, "resume", false) == "" and host.command() == "")
  assert(host.handle(state, "fast", true) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  check(state, "hold", false, "pause", "")
  check(state, "quiet", false, "pause", "silent")
  check(state, "run", false, "speed", "4")
  check(state, "continue", true, "speed", "4")
  return nil
end

return {
  cases = cases,
  route = route,
  replacement_route = replacement_route,
  actions = actions,
  replacement = replacement,
}
