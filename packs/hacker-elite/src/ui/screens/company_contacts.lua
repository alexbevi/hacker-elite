-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = (...).remote.prefix .. "company-contact."
local unlisted = prefix .. "unlisted"

local function format(key, value)
  if not value then return unlisted end
  host.string_arg("value", value)
  return host.format(prefix .. key)
end

local function email_part(name)
  local bytes = {}
  for i = 1, #name do
    local c = string.sub(name, i, i)
    bytes[i] = (c == " " or c == "." or c == "'") and "_" or c
  end
  return table.concat(bytes)
end

local function contact(name, phone, can_add, domain)
  return {
    name = name,
    email = domain and email_part(name) .. domain,
    phone = domain and phone,
    can_add = can_add,
  }
end

local function draw_column(id, x, role, person)
  local function row(suffix, label, y, width)
    host.text(id .. suffix, label, "clipped-body", x, y, width, 15, "", "")
  end

  row("title", prefix .. role, 150, 150)
  row("", format("value", person.name), 170, 150)
  row("email", format("email", person.email), 190, 250)
  row("tel", format("phone", person.phone), 210, 150)

  if person.can_add then
    host.image(id .. "add", "add.tif", "add_h.tif", "add_c.tif", x - 15, 211, 13, 13, 100,
               role, prefix .. "add.tooltip")
  end
end

local function open()
  return "contacts"
end

local function handle(state, action, bank)
  if bank and (action == "back" or action == "escape") then
    host.command("back", "bank.public-menu")
  elseif action == "director" or action == "administrator" then
    host.command("add", action)
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, company, bank,
                       director, director_phone, add_director, admin, admin_phone, add_admin)
  host.text("companyscreen_maintitle", format("title", company), "title", 80, 60, 350, 25, "", "")
  host.text("companyscreen_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
  host.text("companyscreen_contactdetails", prefix .. "heading", "title", 40, 120, 300, 25, "", "")

  local domain = director_phone and admin_phone and "@" .. email_part(company) .. ".net"
  draw_column("companyscreen_md", 50, "director", contact(director, director_phone, add_director, domain))
  draw_column("companyscreen_admin", 300, "administrator", contact(admin, admin_phone, add_admin, domain))

  if bank then
    host.text("companyscreen_back", prefix .. "back.label", "button", 300, 250, 60, 15,
              "back", prefix .. "back.tooltip")
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
