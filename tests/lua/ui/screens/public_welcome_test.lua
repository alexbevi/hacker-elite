-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:public-welcome"
  host.test("destinations", target, "")
  host.test("pause", target, "")
  host.test("replacement", target, "reception")
  return nil
end

local function destinations()
  local state = host.open()
  for _, action in ipairs({"ok", "return"}) do
    assert(host.resolve(state, action, true, "company") == state)
    assert(host.command() == "contacts" and host.argument() == "")
    for _, site in ipairs({"internic", "stock-market"}) do
      assert(host.resolve(state, action, true, site) == state)
      assert(host.command() == "menu" and host.argument() == "")
    end
    assert(host.resolve(state, action, true, "bank") == "" and host.command() == "")
  end
  assert(host.resolve(state, "menu", true, "company") == "" and host.command() == "")
  return nil
end

local function pause()
  local state = host.open()
  assert(host.resolve(state, "return", false, "company") == "" and host.command() == "")
  assert(host.resolve(state, "ok", false, "company") == state and host.command() == "contacts")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.resolve(state, "return", true, "company") == "" and host.command() == "")
  assert(host.resolve(state, "visit", true, "company") == state and host.command() == "contacts")
  return nil
end

return { cases = cases, destinations = destinations, pause = pause, replacement = replacement }
