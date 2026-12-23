-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "teller"
end

local function handle(state, action)
  if action == "history" then
    host.command("statement", "")
  elseif action == "invalid" then
    host.command("account", "")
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
  return "form"
end

return { open = open, handle = handle, compose = compose }
