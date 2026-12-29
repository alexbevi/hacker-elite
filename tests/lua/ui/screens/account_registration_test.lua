-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("edit", "hacker-elite:account-registration", "")
  host.test("confirmation", "hacker-elite:account-registration", "")
  host.test("navigation", "hacker-elite:account-registration-navigation", "")
  return nil
end

local confirmations = {
  bank = "bank.registration-confirmation",
  stock = "stock-market.registration-confirmation",
}

local function expect(confirmed, action, command)
  for _, service in ipairs({"bank", "stock"}) do
    local state = host.open()
    local next = host.resolve(state, action, confirmed, service)
    assert(next == (command and state or ""))
    assert(host.command() == (command or ""))
    assert(host.argument() == (command == "submit" and confirmations[service] or ""))
  end
end

local function edit()
  expect(false, "submit", "submit")
  expect(false, "cancel", "cancel")
  expect(false, "edit")
  expect(false, "continue")
  expect(false, "return")
  return nil
end

local function confirmation()
  expect(true, "return", "continue")
  expect(true, "continue", "continue")
  expect(true, "submit")
  expect(true, "cancel")
  return nil
end

local function navigation()
  local choose = host.step_text_with_options
  for _, service in ipairs({"bank", "stock-market"}) do
    local public = service .. ".public-menu"
    local account = service == "bank" and "bank.customer-menu" or "stock-market.menu"
    assert(choose("handle", service, "editing", "", public, "") == public)
    assert(choose("handle", service, "confirmed", "", public, account) == account)
    assert(choose("handle", service, "confirmed", public, public, account) == public)
  end
  return nil
end

return { cases = cases, edit = edit, confirmation = confirmation, navigation = navigation }
