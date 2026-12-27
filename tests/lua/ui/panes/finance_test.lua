-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("default", "hacker-elite:finance-pane", "")
  host.test("replacement", "hacker-elite:finance-pane", "alternate-finance")
  return nil
end

local function route()
  assert(host.lookup("pane.finance") == "hacker-elite:finance-pane")
  assert(host.collection() == "player-accounts" and host.snapshot() == "")
  assert(host.event("pane.finance", "action", "account", 0, 0, false) == "account")
  return nil
end

local function default()
  local state = host.open()
  assert(host.handle(state, "account", false) == state and host.command() == "select")
  assert(host.handle(state, "account", true) == state and host.command() == "dial")
  assert(host.handle(state, "close", false) == state and host.command() == "close")
  assert(host.handle(state, "back", false) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "account", true) == "" and host.command() == "")
  assert(host.handle(state, "back", false) == state and host.command() == "close")
  return nil
end

return { cases = cases, route = route, default = default, replacement = replacement }
