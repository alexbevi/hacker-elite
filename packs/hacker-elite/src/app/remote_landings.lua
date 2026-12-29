-- SPDX-License-Identifier: GPL-3.0-or-later
local defaults = {
  gateway = "gateway.links",
  ["public-server"] = "public-server.about",
  phone = "phone.call",

  internal = "internal.userid",
  company = "company.userid",
  files = "files.userid",
  test = "test.welcome",
  academic = "academic.welcome",
  ["social-security"] = "social-security.welcome",
  criminal = "criminal.welcome",
  mainframe = "mainframe.challenges",
  ["plot-personal"] = "plot-personal.password",
  protovision = "protovision.password",

  bank = "bank.public-menu",
  ["stock-market"] = "stock-market.public-welcome",
  internic = "internic.public-welcome",
  ["company-public"] = "company.public-welcome",
  ["lan-router"] = "lan.status",
  ["access-terminal"] = "service.notice",
  ["fixed-notice"] = "service.notice",
  -- Topic sites delegate Welcome selection to public-topic-form.
  introversion = "public-welcome",
  andromeda = "public-welcome",
}

local public_menu = {bank = "bank.public-menu", internic = "internic.public-menu",
  ["stock-market"] = "stock-market.public-menu"}
local topic_sites = {introversion = true, andromeda = true}
local exact = {
  ["gateway.links"] = {"links", "links"},
  ["phone.call"] = {"timed-form", "call"},
  ["lan.status"] = {"public-service", "public-welcome"},
  ["service.notice"] = {"public-service", "public-welcome"},
  ["public-welcome"] = {"public-service", "public-welcome"},
}
local page_suffix = {
  about = {"public-server", "about"},
  menu = {"public-server", "menu"},
  challenges = {"challenges", "challenges"},
  password = {"password", "password"},
  welcome = {"computer", "welcome"},
  userid = {"computer", "userid"},
  ["public-welcome"] = {"public-service", "public-welcome"},
  ["public-menu"] = {"public-service", "public-menu"},
}

local function canonical(site, requested)
  if requested == "links" and site == "gateway" then return defaults.gateway end
  if requested == "call" and site == "phone" then return defaults.phone end
  if requested == "public-menu" then return public_menu[site] end
  if requested == "public-welcome" then
    if topic_sites[site] then return requested end
    local initial = defaults[site]
    local adapter = exact[initial]
    local suffix = ".public-welcome"
    if (adapter and adapter[2] == "public-welcome") or (initial and initial:sub(-#suffix) == suffix) then
      return initial
    end
    return nil
  end
  if page_suffix[requested] then return site .. "." .. requested end
  return requested
end

local function resolve(site, requested, legacy_challenges)
  local operation = canonical(site, requested)
  if not operation then return end
  local adapter = exact[operation]
  if not adapter then
    local prefix = (site == "company-public" and "company" or site) .. "."
    if operation:sub(1, #prefix) ~= prefix then return end
    adapter = page_suffix[operation:sub(#prefix + 1)]
  end
  if not adapter then return end
  if operation == "mainframe.challenges" and (legacy_challenges or requested == "challenges") then
    operation = "challenges"
  end
  return adapter[1], operation, adapter[2]
end

return {defaults = defaults, resolve = resolve}
