-- SPDX-License-Identifier: GPL-3.0-or-later

local routes = {
  academic = "academic.records",
  criminal = "criminal.records",
  ["social-security"] = "social-security.records",
}

local function handle(site, requested)
  if routes[site] then return routes[site] end
  if requested ~= "" then return requested end
  return "records.read"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
