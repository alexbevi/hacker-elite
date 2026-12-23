-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:remote.company-contact."

local function button(id, label, y)
  host.text(id, label, "button", 80, y, 180, 20, id, "")
end

local function contact(id, name, y)
  host.string_arg("value", name)
  button(id, host.format(prefix .. "value"), y)
end

local function open()
  return "book"
end

local function handle(state, action, bank)
  if action == "save_director" then
    host.command("add", "director")
  elseif action == "save_admin" or action == "retry_admin" then
    host.command("add", "administrator")
  elseif action == "return_to_bank" and bank then
    host.command("back", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, company, bank,
                       director, director_phone, add_director, admin, admin_phone, add_admin)
  assert(director_phone == admin_phone and company == "Fixture Company")
  if add_director then contact("save_director", director, 150) end
  if add_admin then contact("save_admin", admin, 180) end
  button("retry_admin", prefix .. "administrator", 210)
  if bank then button("return_to_bank", prefix .. "back.label", 240) end
  return "form"
end

return { open = open, handle = handle, compose = compose }
