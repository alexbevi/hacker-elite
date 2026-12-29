-- SPDX-License-Identifier: GPL-3.0-or-later
local service_returns = {
  internic = { directory = "public-menu", logs = "public-administration" },
  bank = { statement = "bank-menu", logs = "public-administration", records = "public-administration" },
  ["plot-personal"] = { files = "personal-menu" },
}

local function administration_allowed(page, site, parent)
  if site == "internal" then
    return parent == "administration" or page == "files" or page == "logs" or page == "console"
  end
  return (site == "company" or site == "stock-market") and
    (parent == "administration" or page == "logs" or page == "console")
end

local function handle(page, site, parent, native_child, ...)
  local available = {}
  for _, name in ipairs({...}) do available[name] = true end

  local site_returns = service_returns[site]
  local service = site_returns and site_returns[page]
  if service then return available[service] and service or "" end

  local offered = {}
  if available["main-menu"] and (parent ~= "" or native_child) then
    table.insert(offered, "main-menu")
  end
  if available.administration and administration_allowed(page, site, parent) then
    table.insert(offered, "administration")
  end
  return table.concat(offered, " ")
end

return { handle = handle }
