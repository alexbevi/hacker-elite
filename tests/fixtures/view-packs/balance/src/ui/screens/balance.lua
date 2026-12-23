-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:desktop.bank.account."

local function open()
  return "summary"
end

local function handle(state, action)
  if action ~= "back" then return "" end
  host.command("menu", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, bank, owner, number, balance)
  if initial then
    host.field("amount", 100, 160, 180, 20, "value")
    host.text("back", prefix .. "close", "button", 100, 210, 100, 20, "back", "")
  end
  host.integer_arg("balance", balance)
  host.caption("amount", host.format(prefix .. "balance"), "", 0)
  host.refresh_after(2)
  return "form"
end

return { open = open, handle = handle, compose = compose }
