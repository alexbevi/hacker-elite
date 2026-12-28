-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:public-menu"
  host.test("public", target, "")
  host.test("administration", target, "")
  host.test("replacement", target, "directory")
  return nil
end

local function route(site, admin, action, destination)
  local state = host.open()
  local result = host.route(state, action, true, site, admin)
  if destination then
    assert(result == state and host.command() == "select" and host.argument() == destination)
  else
    assert(result == "" and host.command() == "")
  end
end

local function public()
  route("bank", false, "create", "bank.registration")
  route("bank", false, "manage", "bank.userid")
  route("bank", false, "admin", "administration")
  route("bank", false, "about", "bank.contacts")
  route("bank", false, "unavailable", "unavailable")
  route("internic", false, "admin", "internic.password")
  route("internic", false, "browse", "internic.directory")
  route("stock-market", false, "login", "stock-market.userid")
  route("stock-market", false, "register", "stock-market.registration")
  route("stock-market", false, "information", "stock-market.public-welcome")
  route("stock-market", false, "admin")
  route("bank", false, "accounts")
  return nil
end

local function administration()
  for _, site in ipairs({"bank", "internic"}) do
    route(site, true, "logs", "logs.read")
    route(site, true, "exit", "menu")
    route(site, true, "admin")
    route(site, true, "unavailable")
  end
  route("bank", true, "accounts", "records.read")
  route("internic", true, "accounts")
  return nil
end

local function replacement()
  route("internic", false, "search", "directory")
  route("internic", false, "browse")
  return nil
end

return { cases = cases, public = public, administration = administration, replacement = replacement }
