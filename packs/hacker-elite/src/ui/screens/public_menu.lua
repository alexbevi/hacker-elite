-- SPDX-License-Identifier: GPL-3.0-or-later
local menu = (...).menu

local menus = {
  bank = {
    {name = "about", page = 1, destination = "contacts", operation = "bank.contacts"},
    {name = "create", page = 4, destination = "open-account", operation = "bank.registration"},
    {name = "manage", page = 2, destination = "customer", operation = "bank.userid"},
    {name = "admin", page = 6, destination = "administration"},
  },
  internic = {
    {name = "browse", page = 2, destination = "directory", operation = "internic.directory"},
    {name = "admin", page = 3, destination = "password", operation = "internic.password"},
  },
  ["stock-market"] = {
    {name = "login", page = 4, destination = "login", operation = "stock-market.userid"},
    {name = "register", page = 2, destination = "register", operation = "stock-market.registration"},
    {name = "information", page = 0, destination = "information", operation = "stock-market.public-welcome"},
  },
}

local administration = {
  bank = {
    {name = "accounts", page = 17, destination = "records", operation = "records.read", opacity = 85},
    {name = "logs", page = 18, destination = "logs", operation = "logs.read"},
    {name = "exit", page = 0, destination = "menu"},
  },
  internic = {
    {name = "logs", page = 5, destination = "logs", operation = "logs.read"},
    {name = "exit", page = 1, destination = "menu"},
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
      host.command("select", option.operation or option.destination)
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
    if not host.permitted(option.destination) then action = admin and "" or "unavailable" end
    rows[i] = {page = option.page, label = key .. ".label", tip = key .. ".tooltip",
               action = action, opacity = option.opacity}
  end
  menu.draw(address, title, prefix .. "subtitle", rows)
  return "form"
end

return { open = open, handle = handle, compose = compose }
