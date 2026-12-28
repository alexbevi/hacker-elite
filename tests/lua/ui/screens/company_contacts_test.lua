-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:company-contacts"
  host.test("add", target, "")
  host.test("navigation", target, "")
  host.test("replacement", target, "addressbook")
  return nil
end

local function add()
  local state = host.open()
  for _, bank in ipairs({false, true}) do
    for _, role in ipairs({"director", "administrator"}) do
      assert(host.handle(state, role, bank) == state)
      assert(host.command() == "add" and host.argument() == role)
    end
    assert(host.handle(state, "unknown", bank) == "" and host.command() == "")
  end
  return nil
end

local function navigation()
  local state = host.open()
  for _, action in ipairs({"escape", "back"}) do
    assert(host.handle(state, action, false) == "" and host.command() == "")
    assert(host.handle(state, action, true) == state)
    assert(host.command() == "back" and host.argument() == "bank.public-menu")
  end
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "escape", true) == "" and host.command() == "")
  assert(host.handle(state, "return_to_bank", true) == state and host.command() == "back")
  assert(host.handle(state, "save_director", true) == state)
  assert(host.command() == "add" and host.argument() == "director")
  return nil
end

return { cases = cases, add = add, navigation = navigation, replacement = replacement }
