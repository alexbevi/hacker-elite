-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("actions", "hacker-elite:hud-header", "")
  host.test("replacement", "hacker-elite:hud-header", "compact-header")
  return nil
end

local function route()
  assert(host.lookup("hud.header") == "hacker-elite:hud-header")
  assert(host.event("hud.header", "key", "Return", 0, 0, false) == "")
  assert(host.event("hud.header", "action", "fast", 0, 0, false) == "fast")
  return nil
end

local function check(state, action, responding, command, argument)
  assert(host.handle(state, action, responding) == state)
  assert(host.command() == command and host.argument() == argument)
end

local function actions()
  local state = host.open()
  check(state, "logoff", false, "logoff", "")
  check(state, "paused", false, "pause", "")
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
  check(state, "continue", true, "speed", "4")
  return nil
end

return { cases = cases, route = route, actions = actions, replacement = replacement }
