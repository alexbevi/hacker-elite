-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("destination_and_bank", "hacker-elite:desktop-navigation-notice", "")
  host.test("remote_pages", "hacker-elite:desktop-navigation-notice", "")
  return nil
end

local function check(outcome, context, key)
  local id = "hacker-elite:" .. key
  host.expect_strings("notice", id .. ".title", id .. ".body")
  assert(host.step_text("handle", outcome, context) == "notice")
end

local function destination_and_bank()
  check("destination-unavailable", "saved-link", "desktop.destination.unavailable")
  check("bank-page-unavailable", "bank", "desktop.bank.unavailable")
  return nil
end

local function remote_pages()
  check("remote-denied", "lan-main-server", "remote.mainframe.denied")
  check("remote-denied", "stock-market", "remote.stock-market.denied")
  check("remote-unavailable", "company", "remote.company.unavailable")
  check("remote-unavailable", "files", "remote.internal.unavailable")
  check("remote-unavailable", "criminal", "ui.action.failed")
  return nil
end

return { cases = cases, destination_and_bank = destination_and_bank, remote_pages = remote_pages }
