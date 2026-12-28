-- SPDX-License-Identifier: GPL-3.0-or-later
local services = {
  bank = {
    id = "bank_registration_", key = "hacker-elite:bank.registration.",
    confirmation = "bank.registration-confirmation", menu = "bank.public-menu", done = "bank.customer-menu",
  },
  stock = {
    id = "stock_registration_", key = "hacker-elite:stock-market.registration.",
    confirmation = "stock-market.registration-confirmation", menu = "stock-market.public-menu", done = "stock-market.menu",
  },
}

local fields = {
  {role = "name", label = "name", style = "boxed"},
  {role = "password", label = "password", style = "password"},
  {role = "confirm", label = "repeat", style = "password"},
}

local function editors(id, key, initial)
  for index, field in ipairs(fields) do
    local y = 123 + (index - 1) * 48
    local control = id .. field.role
    host.text(control .. "_label", key .. field.label, "subtitle", 70, y, 145, 24, "", "")
    host.region(control, 232, y, 213, 24, "edit", "")
    host.editor(field.role, control, field.style)
  end
  host.text(id .. "submit", key .. "create", "button", 70, 287, 148, 24, "submit", "")
  host.text(id .. "cancel", key .. "cancel", "button", 232, 287, 100, 24, "cancel", "")
  host.inputs(initial, id .. "submit")
  host.feedback("rejected", key .. "rejected.title", key .. "rejected.body")
end

local function confirmation(id, key)
  host.text(id .. "message", key .. "confirmation", "body", 70, 111, 370, 90, "", "")
  host.text(id .. "continue", key .. "continue", "button", 70, 230, 125, 24, "continue", "")
end

local function open()
  return "registration"
end

local function handle(state, action, confirmed, service)
  local form = assert(services[service])
  if confirmed then
    if action ~= "continue" and action ~= "return" then return "" end
    host.command("continue", form.done)
  elseif action == "submit" then
    host.command("submit", form.confirmation)
  elseif action == "cancel" then
    host.command("cancel", form.menu)
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, confirmed, service)
  local form = services[service]
  host.use_measured()
  host.text(form.id .. "title", form.key .. (confirmed and "created" or "title"), "title", 70, 65, 370, 30, "", "")
  if confirmed then
    confirmation(form.id, form.key)
  else
    editors(form.id, form.key, service == "stock" and form.key .. "initial-name" or "")
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
