-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_options", "hacker-elite:userid-landing-options", "")
  host.test("choose_first", "hacker-elite:userid-landing", "")
  return nil
end

local function default_options()
  assert(host.view_decision("files") == "files")
  assert(host.view_decision("bank") == "customer-menu")
  assert(host.view_decision("criminal") == "challenges")
  assert(host.view_decision("mainframe") == "challenges")
  assert(host.view_decision("test") == "main-menu files")
  assert(host.view_decision("company") == "main-menu files")
  assert(host.view_decision("uplink") == "main-menu")
  return nil
end

local function choose_first()
  assert(host.select_page("test", "files", "main-menu", "") == "files")
  assert(host.select_page("test", "main-menu", "files", "") == "main-menu")
  return nil
end

return { cases = cases, default_options = default_options, choose_first = choose_first }
