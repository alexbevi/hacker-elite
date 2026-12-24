-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("selection", "hacker-elite:makers", "")
  host.test("replacement", "hacker-elite:makers", "afterword")
  return nil
end

local function route()
  assert(host.lookup("credits") == "hacker-elite:makers")
  assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
  assert(host.event("credits", "action", "delay", 0, 0, false) == "delay")
  assert(host.event("credits", "key", "Return", 0, 0, false) == "")
  return nil
end

local function exit(page, action)
  assert(host.transition(page, action) == page)
  assert(host.command() == "open" and host.argument() == "login")
end

local function selection()
  local current = host.open()
  exit(current, "exit")
  for _, member in ipairs({"delay", "knottenbelt", "morris", "arundel"}) do
    current = host.transition(current, member)
    assert(current == member and host.command() == "")
    assert(host.transition(current, member) == current)
  end
  assert(host.transition(current, "unknown") == "" and host.command() == "")
  exit(current, "exit")
  return nil
end

local function replacement()
  local current = host.open()
  assert(host.transition(current, "delay") == "")
  assert(host.transition(current, "exit") == "" and host.command() == "")
  assert(host.transition(current, "read") == "read")
  exit("read", "leave")
  return nil
end

return { cases = cases, route = route, selection = selection, replacement = replacement }
