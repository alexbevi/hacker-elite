-- SPDX-License-Identifier: GPL-3.0-or-later
local server = {test = true, company = true, mainframe = true, ["lan-main-server"] = true}
local records = {company = true, academic = true, ["social-security"] = true, criminal = true}

local function eligible(child, site, admin)
  if child == "administration-menu" then
    return not admin
  end
  if child == "security" then
    return site == "criminal" or admin
  end
  if site == "internal" and not admin then return true end
  if child == "files.list" then return site == "internal" or server[site] end
  if child == "console.open" then return server[site] end
  if child == "records.read" then return records[site] end
  if child == "links.list" then return site == "company" end
  if child == "stocks.browse" then return site == "stock-market" end
  return child == "logs.read"
end

local function handle(site, admin, operation, ...)
  local result = {}
  for _, child in ipairs({...}) do
    if eligible(child, site, admin) then
      result[#result + 1] = child
    end
  end
  return table.concat(result, " ")
end

return {handle = handle}
