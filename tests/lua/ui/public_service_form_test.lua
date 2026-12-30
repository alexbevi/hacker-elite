-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("defaults", "hacker-elite:public-service-form", "")
  return nil
end

local function defaults()
  local function expect(site, phase, operation)
    assert(host.public_service_form(site, phase) == operation)
  end
  expect("bank", "menu", "bank.public-menu")
  expect("bank", "administration", "bank.public-admin")
  expect("bank", "welcome", "")
  expect("internic", "welcome", "internic.public-welcome")
  expect("internic", "menu", "internic.public-menu")
  expect("internic", "administration", "internic.public-admin")
  expect("stock-market", "welcome", "stock-market.public-welcome")
  expect("stock-market", "menu", "stock-market.public-menu")
  expect("stock-market", "administration", "")
  expect("company-public", "welcome", "company.public-welcome")
  expect("lan-router", "welcome", "lan.status")
  expect("access-terminal", "welcome", "service.notice")
  expect("fixed-notice", "welcome", "service.notice")
  return nil
end

return {cases = cases, defaults = defaults}
