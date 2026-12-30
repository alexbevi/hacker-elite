-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-password"
  host.test("routing", target, "")
  host.test("replacement", target, "passcode")
  return nil
end

local function request(state, action, command)
  assert(host.handle(state, action, true) == state)
  assert(host.command() == command and host.argument() == "")
end

local function routing()
  local state = host.open()
  for _, action in ipairs({"target", "prefill"}) do
    request(state, action, action)
    assert(host.handle(state, action, false) == "" and host.command() == "")
  end
  request(state, "poll", "submit")
  assert(host.handle(state, "poll", false) == "" and host.command() == "")
  for _, action in ipairs({"submit", "return", "escape", "grant"}) do
    assert(host.handle(state, action, true) == "" and host.command() == "")
  end
  return nil
end

local function replacement()
  local state = host.open()
  request(state, "aim", "target")
  request(state, "remember", "prefill")
  assert(host.handle(state, "target", true) == "" and host.command() == "")
  return nil
end

return { cases = cases, routing = routing, replacement = replacement }
