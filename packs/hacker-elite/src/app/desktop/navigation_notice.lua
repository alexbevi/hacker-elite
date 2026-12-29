-- SPDX-License-Identifier: GPL-3.0-or-later

local remote_sites = {
  mainframe = "mainframe",
  ["lan-main-server"] = "mainframe",
  criminal = "criminal",
  academic = "academic",
  ["social-security"] = "social-security",
  company = "company",
  ["stock-market"] = "stock-market",
  test = "test",
}

local function notice_key(outcome, context)
  if outcome == "destination-unavailable" then return "desktop.destination.unavailable" end
  if outcome == "bank-page-unavailable" then return "desktop.bank.unavailable" end
  if outcome == "remote-unavailable" and context == "criminal" then return "ui.action.failed" end

  local suffix = outcome == "remote-denied" and "denied" or "unavailable"
  return "remote." .. (remote_sites[context] or "internal") .. "." .. suffix
end

local function handle(outcome, context)
  local key = "hacker-elite:" .. notice_key(outcome, context)
  host.notice(key .. ".title", key .. ".body")
  return "notice"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
