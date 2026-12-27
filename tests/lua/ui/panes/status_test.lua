-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("default", "hacker-elite:status-pane", "")
  host.test("replacement", "hacker-elite:status-pane", "alternate-status")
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
  cases = cases,
  default = function() return close_action("inspect", "close") end,
  replacement = function() return close_action("close", "dismiss") end,
}
