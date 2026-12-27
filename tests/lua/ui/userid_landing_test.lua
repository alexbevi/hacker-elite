-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_landings", "hacker-elite:userid-landing", "")
  return nil
end

local function default_landings()
  assert(host.view_decision("files") == "files")
  assert(host.view_decision("bank") == "customer-menu")
  assert(host.view_decision("criminal") == "challenges")
  assert(host.view_decision("mainframe") == "challenges")
  assert(host.view_decision("test") == "main-menu")
  assert(host.view_decision("company") == "main-menu")
  return nil
end

return { cases = cases, default_landings = default_landings }
