-- SPDX-License-Identifier: GPL-3.0-or-later
local menu = (...).menu
local prefix = "hacker-elite:desktop.bank.menu."
local options = {"account", "statement", "transfer", "loans", "done"}
local controls = {title = "bank_maintitle", subtitle = "bank_subtitle"}
local operations = {
  account = "bank.account-overview",
  statement = "bank.statement.read",
  transfer = "bank.payment",
  done = "bank.public-menu",
}

function controls.row(address, row, index)
  return "bank_icon" .. index, "bank_option" .. index
end

local function destination(action, customer, manage, account, statement)
  if not manage then return nil end
  if action == "account" then return account and "account" or nil end
  if action == "statement" and not statement then return nil end
  if action == "loans" then return "unavailable" end
  if action == "statement" or action == "transfer" or action == "done" then
    return customer and action or "unavailable"
  end
end

local function open()
  return "menu"
end

local function handle(state, action, customer, manage, account, statement)
  local target = destination(action, customer, manage, account, statement)
  if not target then return "" end
  local operation = operations[target]
  if operation then host.command("navigate", operation)
  else host.command("unavailable", "") end
  return state
end

local function compose(state, address, initial, count, selected, changed, bank, customer, manage, account, statement)
  host.string_arg("bank", bank)
  local title = host.format(prefix .. "title")
  local rows = {}
  for i, name in ipairs(options) do
    local key = prefix .. name
    local enabled = destination(name, customer, manage, account, statement)
    rows[i] = {label = key .. ".label", tip = key .. ".tooltip", action = enabled and name or ""}
  end
  menu.draw(address, title, prefix .. "subtitle", rows, controls)
  return "form"
end

return { open = open, handle = handle, compose = compose }
