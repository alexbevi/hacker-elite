-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(transition, site)
  if transition == "site-closed" and site == "fixed-notice" then
    return "service.notice"
  end
  if transition == "security-reset" then
    if site == "mainframe" then return "challenges" end
    if site == "company" or site == "files" then return site .. ".userid" end
  end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
