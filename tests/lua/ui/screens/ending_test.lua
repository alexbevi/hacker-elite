-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("routes", "hacker-elite:entry", "")
  host.test("exit", "hacker-elite:ending", "")
  host.test("replacement", "hacker-elite:ending", "brief-ending")
  return nil
end

local function routes()
  for _, operation in ipairs({"ending", "gateway.loss"}) do
    assert(host.lookup(operation) == "hacker-elite:ending")
    assert(host.event(operation, "key", "Return", 0, 0, false) == "")
    assert(host.event(operation, "action", "return", 0, 0, false) == "return")
  end
  return nil
end

local function check(action)
  local state = host.open()
  assert(host.transition(state, "inspect") == "" and host.command() == "")
  assert(host.transition(state, action) == state)
  assert(host.command() == "open" and host.argument() == "login")
  return nil
end

return {
  cases = cases,
  routes = routes,
  exit = function() return check("return") end,
  replacement = function() return check("leave") end,
}
