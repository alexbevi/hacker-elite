-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(site, closed, revoked, had_principal)
  if closed then return "service.notice" end
  if not revoked then return "" end
  if site == "mainframe" then return "challenges" end
  if had_principal and (site == "company" or site == "files") then
    return site .. ".userid"
  end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
