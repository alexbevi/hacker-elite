-- SPDX-License-Identifier: GPL-3.0-or-later
local site_returns = {
  internic = {directory = "public-menu", logs = "public-administration"},
  bank = {statement = "bank-menu", logs = "public-administration", records = "public-administration"},
  ["plot-personal"] = {files = "personal-menu"},
  internal = {files = "administration", logs = "administration", console = "administration"},
  company = {logs = "administration", console = "administration"},
}
local menu_returns = {links = "main-menu", quotes = "main-menu", console = "main-menu"}

local function handle(page, site, parent, ...)
  local routes = site_returns[site]
  local preferred = routes and routes[page]
  if site == "stock-market" and page == "logs" then preferred = "administration" end
  preferred = preferred or menu_returns[page] or parent

  for _, target in ipairs({...}) do
    if target == preferred then return target end
  end
  return (...) or ""
end

return {handle = handle}
