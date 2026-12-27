-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("default", "hacker-elite:gateway-layout", "")
  host.test("replacement", "hacker-elite:gateway-layout", "alternate-layout")
  return nil
end

local function actions(close, ignore)
  local state = host.open()
  assert(host.transition(state, ignore) == "" and host.command() == "")
  assert(host.transition(state, close) == state)
  assert(host.command() == "close" and host.argument() == "")
  return nil
end

return {
  cases = cases,
  default = function() return actions("close", "layout") end,
  replacement = function() return actions("return", "close") end,
}
