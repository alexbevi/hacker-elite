-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("leave", "hacker-elite:agent-rankings", "")
  host.test("replacement", "hacker-elite:agent-rankings", "podium")
  return nil
end

local function check_actions(close, ignore)
  local state = host.open()
  for _, action in ipairs(close) do
    assert(host.handle(state, action, false) == state)
    assert(host.command() == "close" and host.argument() == "")
  end
  assert(host.handle(state, ignore, true) == "" and host.command() == "")
end

local function leave()
  check_actions({"exit", "escape"}, "return")
  return nil
end

local function replacement()
  check_actions({"back", "return"}, "escape")
  return nil
end

return { cases = cases, leave = leave, replacement = replacement }
