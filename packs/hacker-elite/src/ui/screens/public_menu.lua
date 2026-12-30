-- SPDX-License-Identifier: GPL-3.0-or-later
local menu = (...).menu

local menus = {
  bank = {
    {name = "about", page = 1, operation = "bank.contacts"},
    {name = "create", page = 4, operation = "bank.registration"},
    {name = "manage", page = 2, operation = "bank.userid"},
    {name = "admin", page = 6, operation = "administration"},
  },
  internic = {
    {name = "browse", page = 2, operation = "internic.directory"},
    {name = "admin", page = 3, operation = "internic.password"},
  },
  ["stock-market"] = {
    {name = "login", page = 4, operation = "stock-market.userid"},
    {name = "register", page = 2, operation = "stock-market.registration"},
    {name = "information", page = 0, operation = "stock-market.public-welcome"},
  },
}

local administration = {
  bank = {
    {name = "accounts", page = 17, operation = "records.read", opacity = 85},
    {name = "logs", page = 18, operation = "logs.read"},
    {name = "exit", page = 0, operation = "menu"},
  },
  internic = {
    {name = "logs", page = 5, operation = "logs.read"},
    {name = "exit", page = 1, operation = "menu"},
  },
}

local function open()
  return "menu"
end

local function options(site, admin)
  return (admin and administration or menus)[site]
end

local function handle(state, action, running, site, admin)
  if action == "unavailable" and not admin then
    host.command("select", "unavailable")
    return state
  end
  for _, option in ipairs(options(site, admin) or {}) do
    if option.name == action then
      host.command("select", option.operation)
      return state
    end
  end
  return ""
end

local function compose(state, address, initial, count, selected, changed, site, admin, company)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local title = prefix .. "title"
  if site == "bank" then
    host.string_arg("company", company)
    title = host.format(title)
  end

  local rows = {}
  prefix = prefix .. (admin and "admin." or "menu.")
  for i, option in ipairs(options(site, admin)) do
    local key = prefix .. option.name
    local action = option.name
    if not host.permitted(option.operation) then action = admin and "" or "unavailable" end
    rows[i] = {page = option.page, label = key .. ".label", tip = key .. ".tooltip",
               action = action, opacity = option.opacity}
  end
  menu.draw(address, title, prefix .. "subtitle", rows)
  return "form"
end

return { open = open, handle = handle, compose = compose }
