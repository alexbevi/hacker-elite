-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-cypher"
  host.test("routing", target, "")
  host.test("replacement", target, "matrix")
  return nil
end

local function expect(state, action, command)
  assert(host.handle(state, action, false) == state)
  assert(host.command() == command and host.argument() == "")
end

local function routing()
  local state = host.open()
  expect(state, "target", "target")
  expect(state, "proceed", "proceed")
  for _, action in ipairs({"grant", "lock", "password", "return", "escape"}) do
    assert(host.handle(state, action, true) == "" and host.command() == "")
  end
  return nil
end

local function replacement()
  local state = host.open()
  expect(state, "aim", "target")
  expect(state, "check", "proceed")
  assert(host.handle(state, "target", true) == "" and host.command() == "")
  return nil
end

return { cases = cases, routing = routing, replacement = replacement }
