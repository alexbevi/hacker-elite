-- SPDX-License-Identifier: GPL-3.0-or-later

local aliases = {
  welcome = {
    company = {contacts = "company.contacts"},
    internic = {menu = "internic.public-menu"},
    ["stock-market"] = {menu = "stock-market.public-menu"},
    introversion = {password = "introversion.password"},
  },
  public = {
    bank = {contacts = "bank.contacts", ["open-account"] = "bank.registration", customer = "bank.userid"},
    internic = {directory = "internic.directory", password = "internic.password"},
    ["stock-market"] = {login = "stock-market.userid", register = "stock-market.registration",
                       information = "stock-market.public-welcome"},
  },
  administration = {
    bank = {logs = "logs.read", records = "records.read"},
    internic = {logs = "logs.read"},
  },
}

local function handle(site, phase, command)
  local group = aliases[phase]
  local commands = group and group[site]
  return commands and commands[command] or ""
end

return {handle = handle}
