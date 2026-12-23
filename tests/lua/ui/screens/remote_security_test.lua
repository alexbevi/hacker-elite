-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-security"
  host.test("routing", target, "")
  host.test("replacement", target, "switches")
  return nil
end

local function routing()
  local state = host.open()
  for _, key in ipairs({"close", "escape"}) do
    assert(host.handle(state, key, false) == state)
    assert(host.command() == "close" and host.argument() == "")
  end
  for _, key in ipairs({"return", "0", "-1", "1.5", "Monitor"}) do
    assert(host.handle(state, key, true) == "" and host.command() == "")
  end
  assert(host.handle(state, "2", false) == state and host.command() == "")
  assert(host.handle(state, "2", true) == state)
  assert(host.command() == "toggle" and host.argument() == "2")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "switch", true) == state)
  assert(host.command() == "toggle" and host.argument() == "2")
  assert(host.handle(state, "escape", true) == "" and host.command() == "")
  assert(host.handle(state, "return", true) == state and host.command() == "close")
  return nil
end

return { cases = cases, routing = routing, replacement = replacement }
