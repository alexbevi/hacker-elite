-- SPDX-License-Identifier: GPL-3.0-or-later
local function option(name, page)
  return {name = name, page = page}
end

local records = {option("records", 5), option("logs", 4)}
local server = {option("files", 4), option("logs", 5), option("console", 6)}
local options = {
  ["internal.menu"] = {
    option("news", 11), option("missions", 4), option("software", 6),
    option("hardware", 7), option("gateway", 8), option("rankings", 12),
    option("help", 20), option("admin", 13),
  },
  ["test.menu"] = {option("files", 4), option("logs", 3), option("console", 5)},
  ["company.menu"] = {option("files", 2), option("records", 4), option("links", 6), option("admin", 7)},
  ["mainframe.menu"] = server,
  ["lan-main-server.menu"] = server,
  ["academic.menu"] = records,
  ["social-security.menu"] = records,
  ["criminal.menu"] = {option("records", 7), option("logs", 6), option("security", 9)},
  ["stock-market.menu"] = {option("quotes", 7), option("admin", 8)},
  ["internal.admin"] = {option("files", 14), option("security", 9), option("logs", 10), option("exit", 1)},
  ["company.admin"] = {option("logs", 3), option("security", 5), option("console", 8), option("exit", 1)},
  ["stock-market.admin"] = {option("logs", 10), option("exit", 5)},
}

local function operation(site, admin)
  return site .. (admin and ".admin" or ".menu")
end

return {options = options, operation = operation}
