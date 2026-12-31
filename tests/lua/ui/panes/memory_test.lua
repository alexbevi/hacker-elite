-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("default", "hacker-elite:memory-pane", "")
  host.test("replacement", "hacker-elite:memory-pane", "alternate-memory")
  return nil
end

local function default()
  local state = host.open()
  assert(host.handle(state, "hover", false) == state and host.command() == "highlight")
  assert(host.input(state, "release", false, 3, 27) == state and host.command() == "target")
  assert(host.argument() == "29")
  assert(host.handle(state, "scroll", false) == state and host.command() == "scroll")
  assert(host.handle(state, "close", false) == state and host.command() == "close")
  assert(host.handle(state, "back", false) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "release", false) == "" and host.command() == "")
  assert(host.handle(state, "back", false) == state and host.command() == "close")
  return nil
end

return { cases = cases, default = default, replacement = replacement }
