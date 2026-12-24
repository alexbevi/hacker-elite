-- SPDX-License-Identifier: GPL-3.0-or-later
local function catalog(site, company, server)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local title = prefix .. "title"
  local body = prefix .. "welcome.body"
  if site == "company" or site == "access-terminal" then
    host.string_arg("company", company)
    title = host.format(title)
  end
  if site == "company" then
    host.string_arg("server", server)
    body = host.format(body)
  end
  return {title = title, subtitle = prefix .. "welcome.subtitle", body = body}, prefix
end

return {catalog = catalog}
