-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:bank-account"
  host.test("navigation", target, "")
  host.test("loans", target, "")
  host.test("replacement", target, "balance")
  return nil
end

local function expect(action, command, running, repay, borrow, destination)
  local state = host.open()
  local result = host.actions(state, action, running, repay, borrow)
  if command then
    assert(result == state and host.command() == command and host.argument() == (destination or ""))
  else
    assert(result == "" and host.command() == "")
  end
end

local function navigation()
  expect("close", "menu", true, false, false, "bank.customer-menu")
  expect("escape", "menu", true, false, false, "bank.customer-menu")
  expect("escape", nil, false, false, false)
  expect("return", nil, true, true, true)
  expect("label", nil, true, true, true)
  return nil
end

local function loans()
  expect("borrow", "borrow", true, false, true, "bank.loan-borrowing")
  expect("repay", "repay", true, true, false, "bank.loan-repayment")
  expect("borrow", nil, true, true, false)
  expect("repay", nil, true, false, true)
  expect("repay", nil, true, false, false)
  return nil
end

local function replacement()
  expect("back", "menu", true, false, false)
  expect("close", nil, true, false, false)
  return nil
end

return { cases = cases, navigation = navigation, loans = loans, replacement = replacement }
