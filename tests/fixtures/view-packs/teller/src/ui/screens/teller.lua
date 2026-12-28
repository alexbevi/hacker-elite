-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "teller"
end

local function handle(state, action)
  if action == "history" then
    host.command("statement", "")
  elseif action == "invalid" then
    host.command("account", "")
  elseif action == "wrong-page" then
    host.command("statement", "bank.account-overview")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, bank, customer, manage, account, statement)
  assert(bank ~= "" and customer and manage and not account and statement)
  local prefix = "hacker-elite:desktop.bank.menu."
  host.text("history", prefix .. "statement.label", "button", 220, 150, 210, 25, "history", "")
  host.slide(20, 150, 1000)
  host.text("invalid", prefix .. "account.label", "button", 220, 200, 210, 25, "invalid", "")
  host.text("wrong-page", prefix .. "statement.label", "button", 220, 245, 210, 25, "wrong-page", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
