-- SPDX-License-Identifier: GPL-3.0-or-later
local landings = {
  files = "files",
  bank = "customer-menu",
  criminal = "challenges",
  mainframe = "challenges",
  test = "main-menu files",
  company = "main-menu files",
  ["lan-main-server"] = "main-menu files",
}

local function handle(site)
  return landings[site] or "main-menu"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
