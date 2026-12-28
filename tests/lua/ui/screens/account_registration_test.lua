-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("edit", "hacker-elite:account-registration", "")
  host.test("confirmation", "hacker-elite:account-registration", "")
  return nil
end

local destinations = {
  bank = { submit = "bank.registration-confirmation", cancel = "bank.public-menu", continue = "bank.customer-menu" },
  stock = { submit = "stock-market.registration-confirmation", cancel = "stock-market.public-menu", continue = "stock-market.menu" },
}

local function expect(confirmed, action, command)
  for _, service in ipairs({"bank", "stock"}) do
    local state = host.open()
    local next = host.resolve(state, action, confirmed, service)
    assert(next == (command and state or ""))
    assert(host.command() == (command or ""))
    assert(host.argument() == (destinations[service][command] or ""))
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

return { cases = cases, edit = edit, confirmation = confirmation }
