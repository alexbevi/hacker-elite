-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:desktop.bank.account."

local function open()
  return "summary"
end

local function handle(state, action, running, repay, borrow)
  if action == "back" then
    host.command("menu", "")
  elseif (action == "repay" and repay) or (action == "borrow" and borrow) then
    host.command(action, "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed,
                       bank, owner, number, balance, loan, rate, repay, borrow)
  if initial then
    host.field("amount", 100, 160, 180, 20, "value")
    if repay then
      host.text("loan-repayment-open", prefix .. "repay", "button", 100, 250, 180, 20, "repay", "")
    end
    if borrow then
      host.text("loan-borrowing-open", prefix .. "borrow", "button", 100, 290, 180, 20, "borrow", "")
    end
    host.text("back", prefix .. "close", "button", 100, 210, 100, 20, "back", "")
  end
  host.integer_arg("balance", balance)
  host.caption("amount", host.format(prefix .. "balance"), "", 0)
  host.refresh_after(2)
  return "form"
end

return { open = open, handle = handle, compose = compose }
