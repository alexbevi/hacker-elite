-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-welcome"
  host.test("advance", target, "")
  host.test("replacement", target, "greeting")
  return nil
end

local function advance()
  local state = host.open()
  for _, action in ipairs({"return", "start"}) do
    for _, running in ipairs({true, false}) do
      assert(host.handle(state, action, running) == state)
      assert(host.command() == "continue" and host.argument() == "")
    end
  end
  for _, action in ipairs({"escape", "files", "Log in"}) do
    assert(host.handle(state, action, true) == "" and host.command() == "")
  end
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "return", true) == "" and host.command() == "")
  assert(host.handle(state, "escape", true) == state and host.command() == "continue")
  return nil
end

return { cases = cases, advance = advance, replacement = replacement }
