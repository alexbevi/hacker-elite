-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("default", "hacker-elite:hardware-pane", "")
  host.test("replacement", "hacker-elite:hardware-pane", "alternate-hardware")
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
  cases = cases,
  default = function() return actions("close", "layout", "show") end,
  replacement = function() return actions("leave", "show", "close") end,
}
