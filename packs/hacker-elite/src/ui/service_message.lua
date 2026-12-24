-- SPDX-License-Identifier: GPL-3.0-or-later
local function site_title(site, company)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local title = prefix .. "title"
  if site == "plot-personal" then
    host.string_arg("owner", company)
    title = host.format(title)
  elseif site == "company" or site == "access-terminal" or site == "lan-router" then
    host.string_arg("company", company)
    title = host.format(title)
  end
  return title, prefix
end

local function catalog(site, company, server)
  local title, prefix = site_title(site, company)
  local body = prefix .. "welcome.body"
  if site == "company" then
    host.string_arg("server", server)
    body = host.format(body)
  end
  return {title = title, subtitle = prefix .. "welcome.subtitle", body = body}, prefix
end

return {catalog = catalog, title = site_title}
