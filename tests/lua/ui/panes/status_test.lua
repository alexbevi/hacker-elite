-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("default", "hacker-elite:status-pane", "")
  host.test("replacement", "hacker-elite:status-pane", "alternate-status")
  return nil
end

local function route()
  assert(host.lookup("pane.status") == "hacker-elite:status-pane")
  assert(host.snapshot() == "agent-status" and host.collection() == "")
  assert(host.event("pane.status", "key", "Escape", 0, 0, false) == "")
  assert(host.event("pane.status", "action", "dismiss", 0, 0, false) == "dismiss")
  return nil
end

local function close_action(ignored, close)
  local state = host.open()
  host.transition(state, ignored)
  assert(host.command() == "")
  assert(host.transition(state, close) == state)
  assert(host.command() == "close" and host.argument() == "")
  return nil
end

return {
  cases = cases, route = route,
  default = function() return close_action("inspect", "close") end,
  replacement = function() return close_action("close", "dismiss") end,
}
