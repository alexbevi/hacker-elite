-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  for _, name in ipairs({"transfers", "loans", "routing"}) do
    host.test(name, "hacker-elite:bank-transfer", "")
  end
  return nil
end

local function expect(mode, phase, action, running, amount, destination, name, argument)
  local state = host.open()
  local source = "000000000000006trailing"
  local bank = "1234567890123456789012é"
  local expected_action = name and state or ""
  if name == "submit" then
    if mode == "transfer" then
      host.expect_transfer("submit_transfer", "000000000000006", bank:sub(1, 23), destination:sub(1, 15), argument)
    else
      host.expect_integer("submit_loan", argument)
    end
    name, argument = nil, nil
  end
  local next = host.payment_form(state, action, running, mode, phase, amount, destination, "Fill this in", source, bank)
  assert(next == expected_action)
  assert(host.command() == (name or "") and host.argument() == (argument or ""), action .. " " .. amount)
end

local function transfers()
  local function submit(value, command, amount, target)
    expect("transfer", "edit", "submit", true, value, target or "3", command, amount)
  end
  submit(" +17credits", "submit", 17, "+3")
  submit("-2147483648", "submit", -2147483648)
  submit("2147483647suffix", "submit", 2147483647)
  submit("  -0x", "submit", 0)
  submit("0000000000000179", "submit", 17)
  submit("              42", "submit", 4)
  submit("invalid", "placeholder", "", "Fill this in")
  submit("Fill this in", "placeholder")
  for _, value in ipairs({"", "invalid", "+", "2147483648", "-2147483649", "999999999999999"}) do
    submit(value, "invalid")
  end
  return nil
end

local function loans()
  for _, mode in ipairs({"borrowing", "repayment"}) do
    expect(mode, "edit", "submit", true, "00100", "", "submit", 100)
    expect(mode, "edit", "submit", false, "100", "")
    for _, value in ipairs({"0", "-1", " 1", "+1", "1c", "2147483648"}) do
      expect(mode, "edit", "submit", true, value, "", "invalid")
    end
  end
  return nil
end

local function routing()
  expect("transfer", "edit", "cancel", false, "", "", "menu", "bank.customer-menu")
  expect("transfer", "edit", "return", true, "10", "3")
  expect("transfer", "success", "return", true, "", "", "menu", "bank.customer-menu")
  expect("transfer", "failure", "done", true, "", "", "menu", "bank.customer-menu")
  expect("repayment", "success", "submit", true, "100", "")
  expect("borrowing", "edit", "focus", true, "", "", "focus", "amount")
  return nil
end

return { cases = cases, transfers = transfers, loans = loans, routing = routing }
