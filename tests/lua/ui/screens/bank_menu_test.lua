-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:bank-menu"
  host.test("customer", target, "")
  host.test("permissions", target, "")
  host.test("legacy", target, "")
  host.test("replacement", target, "teller")
  return nil
end

local operations = {
  account = "bank.account-overview",
  statement = "bank.statement.read",
  transfer = "bank.payment",
  done = "bank.public-menu",
}

local function expect(action, target, customer, manage, account, statement, operation)
  local state = host.open()
  local result = host.permissions(state, action, customer, manage, account, statement)
  if target then
    assert(result == state and host.command() == target and host.argument() == (operation or operations[target] or ""))
  else
    assert(result == "" and host.command() == "")
  end
end

local function customer()
  for _, action in ipairs({"account", "statement", "transfer", "done"}) do
    expect(action, action, true, true, true, true)
  end
  expect("loans", "unavailable", true, true, true, true)
  expect("borrow", nil, true, true, true, true)
  expect("12", nil, true, true, true, true)
  return nil
end

local function permissions()
  for _, action in ipairs({"account", "statement", "transfer", "loans", "done"}) do
    expect(action, nil, true, false, true, true)
  end
  expect("account", nil, true, true, false, true)
  expect("statement", "statement", true, true, false, true)
  expect("statement", nil, true, true, true, false)
  expect("account", "account", true, true, true, false)
  expect("done", "done", true, true, false, false)
  return nil
end

local function legacy()
  expect("account", "account", false, true, true, true)
  for _, action in ipairs({"statement", "transfer", "loans", "done"}) do
    expect(action, "unavailable", false, true, true, true)
  end
  return nil
end

local function replacement()
  expect("history", "statement", true, true, false, true, "")
  expect("statement", nil, true, true, false, true)
  return nil
end

return { cases = cases, customer = customer, permissions = permissions, legacy = legacy, replacement = replacement }
