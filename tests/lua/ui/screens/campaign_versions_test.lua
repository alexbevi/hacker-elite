-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:campaign-versions"
  host.test("close", target, "")
  host.test("replacement", target, "briefing")
  return nil
end

local function exits(state, action, running)
  assert(host.handle(state, action, running) == state)
  assert(host.command() == "close" and host.argument() == "")
end

local function close()
  local state = host.open()
  exits(state, "close", true)
  exits(state, "escape", false)
  assert(host.handle(state, "return", true) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  exits(state, "back", false)
  exits(state, "return", true)
  assert(host.handle(state, "escape", false) == "" and host.command() == "")
  return nil
end

return { cases = cases, close = close, replacement = replacement }
