-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("default", "hacker-elite:connection-analysis", "")
  host.test("replacement", "hacker-elite:connection-analysis", "alternate-analysis")
  return nil
end

local function default()
  local state = host.open()
  assert(host.input(state, "select", false, 1, 0) == state and host.command() == "target")
  assert(host.input(state, "select", false, 3, 0) == state and host.command() == "target")
  assert(host.input(state, "select", false, 0, 0) == "" and host.command() == "")
  assert(host.input(state, "select", false, 4, 0) == "" and host.command() == "")
  assert(host.handle(state, "close", false) == state and host.command() == "close")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "ignore", false) == "" and host.command() == "")
  assert(host.handle(state, "back", false) == state and host.command() == "close")
  return nil
end

return { cases = cases, default = default, replacement = replacement }
