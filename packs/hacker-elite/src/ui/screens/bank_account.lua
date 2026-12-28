-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:desktop.bank.account."
local fields = {
  {name = "owner", id = "accountscreen_accountname", width = 200},
  {name = "number", id = "accountscreen_accountnumber"},
  {name = "balance", id = "accountscreen_balance"},
  {name = "loan", id = "accountscreen_loan"},
}

local function formatted(key, argument, value)
  if type(value) == "string" then
    host.string_arg(argument, value)
  else
    host.integer_arg(argument, value)
  end
  return host.format(prefix .. key)
end

local function layout(bank, repay, borrow)
  host.text("accountscreen_maintitle", formatted("title", "bank", bank), "title", 80, 60, 350, 25, "", "")
  host.text("accountscreen_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
  for i, field in ipairs(fields) do
    local y = 150 + (i - 1) * 25
    local key = prefix .. field.name
    host.text(field.id .. "_title", key .. ".label", "button", 70, y, 100, 15, "label", key .. ".tooltip")
    host.field(field.id, 190, y, field.width or 100, 15, "value")
  end
  host.field("accountscreen_loanrate", 300, 225, 80, 15, "value")
  host.text("accountscreen_close", prefix .. "close", "button", 150, 300, 100, 15, "close", prefix .. "close.tooltip")
  if repay then
    host.text("loan-repayment-open", prefix .. "repay", "button", 270, 295, 175, 25, "repay", "")
  end
  if borrow then
    host.text("loan-borrowing-open", prefix .. "borrow", "button", 270, 330, 175, 25, "borrow", "")
  end
end

local function open()
  return "overview"
end

local function handle(state, action, running, repay, borrow)
  if action == "close" or (action == "escape" and running) then
    host.command("menu", "bank.customer-menu")
  elseif action == "repay" and repay then
    host.command("repay", "bank.loan-repayment")
  elseif action == "borrow" and borrow then
    host.command("borrow", "bank.loan-borrowing")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed,
                       bank, owner, number, balance, loan, rate, repay, borrow)
  if initial then layout(bank, repay, borrow) end
  local values = {owner = owner, number = number, balance = balance, loan = loan}
  for _, field in ipairs(fields) do
    host.caption(field.id, formatted(field.name, field.name, values[field.name]), "", 0)
  end
  host.caption("accountscreen_loanrate", formatted("apr", "rate", rate), "", 0)
  host.refresh_after(6)
  return "form"
end

return { open = open, handle = handle, compose = compose }
