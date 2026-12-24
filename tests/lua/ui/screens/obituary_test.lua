-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("destinations", "hacker-elite:obituary", "")
  host.test("replacement", "hacker-elite:obituary", "short-report")
  return nil
end

local function route()
  assert(host.lookup("report") == "hacker-elite:obituary")
  assert(host.event("report", "action", "makers", 0, 0, false) == "makers")
  assert(host.event("report", "key", "Return", 0, 0, false) == "")
  return nil
end

local function opens(state, action, target)
  assert(host.transition(state, action) == state)
  assert(host.command() == "open" and host.argument() == target)
end

local function destinations()
  local state = host.open()
  opens(state, "makers", "credits")
  assert(host.transition(state, "inspect") == "" and host.command() == "")
  opens(state, "return", "login")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.transition(state, "makers") == "" and host.command() == "")
  opens(state, "dismiss", "login")
  return nil
end

return { cases = cases, route = route, destinations = destinations, replacement = replacement }
