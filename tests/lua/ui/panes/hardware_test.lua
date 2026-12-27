-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("default", "hacker-elite:hardware-pane", "")
  host.test("replacement", "hacker-elite:hardware-pane", "alternate-hardware")
  return nil
end

local function route()
  assert(host.lookup("pane.hardware") == "hacker-elite:hardware-pane")
  assert(host.snapshot() == "gateway-hardware" and host.collection() == "")
  assert(host.event("pane.hardware", "key", "Escape", 0, 0, false) == "")
  assert(host.event("pane.hardware", "action", "show", 0, 0, false) == "show")
  return nil
end

local function actions(close, layout, ignored)
  local state = host.open()
  assert(host.transition(state, close) == state)
  assert(host.command() == "close" and host.argument() == "")
  assert(host.transition(state, layout) == state)
  assert(host.command() == "layout" and host.argument() == "")
  assert(host.transition(state, ignored) == "" and host.command() == "")
  return nil
end

return {
  cases = cases, route = route,
  default = function() return actions("close", "layout", "show") end,
  replacement = function() return actions("leave", "show", "close") end,
}
