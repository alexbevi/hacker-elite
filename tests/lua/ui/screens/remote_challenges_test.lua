-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-challenges"
  host.test("children", target, "")
  host.test("finish", target, "")
  host.test("replacement", target, "checklist")
  return nil
end

local function children()
  local state = host.open()
  for _, kind in ipairs({"password", "cypher", "voice"}) do
    assert(host.handle(state, kind, false) == state)
    assert(host.command() == "challenge" and host.argument() == kind)
  end
  return nil
end

local function finish()
  local state = host.open()
  assert(host.handle(state, "proceed", true) == state)
  assert(host.command() == "proceed" and host.argument() == "")
  for _, key in ipairs({"return", "escape", "grant", "Access granted", "1"}) do
    assert(host.handle(state, key, true) == "" and host.command() == "")
  end
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "password", true) == "" and host.command() == "")
  assert(host.handle(state, "next", true) == state)
  assert(host.command() == "challenge" and host.argument() == "password")
  assert(host.handle(state, "finish", true) == state and host.command() == "proceed")
  return nil
end

return { cases = cases, children = children, finish = finish, replacement = replacement }
