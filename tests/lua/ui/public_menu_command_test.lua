-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("aliases", "hacker-elite:public-menu-command", "")
  return nil
end

local function aliases()
  local function expect(site, phase, command, operation)
    assert(host.public_menu_command(site, phase, command) == operation)
  end
  expect("company", "welcome", "contacts", "company.contacts")
  expect("internic", "welcome", "menu", "internic.public-menu")
  expect("stock-market", "welcome", "menu", "stock-market.public-menu")
  expect("introversion", "welcome", "password", "introversion.password")
  expect("bank", "public", "contacts", "bank.contacts")
  expect("bank", "public", "open-account", "bank.registration")
  expect("bank", "public", "customer", "bank.userid")
  expect("internic", "public", "directory", "internic.directory")
  expect("internic", "public", "password", "internic.password")
  expect("stock-market", "public", "login", "stock-market.userid")
  expect("stock-market", "public", "register", "stock-market.registration")
  expect("stock-market", "public", "information", "stock-market.public-welcome")
  expect("bank", "administration", "logs", "logs.read")
  expect("bank", "administration", "records", "records.read")
  expect("internic", "administration", "logs", "logs.read")
  expect("internic", "administration", "records", "")
  expect("internic", "public", "logs", "")
  expect("bank", "public", "password", "")
  return nil
end

return {cases = cases, aliases = aliases}
