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
}

local public_services = {
  bank = {menu = "bank.public-menu", administration = "bank.public-admin"},
  ["stock-market"] = {welcome = "stock-market.public-welcome", menu = "stock-market.public-menu"},
  internic = {welcome = "internic.public-welcome", menu = "internic.public-menu",
              administration = "internic.public-admin"},
  ["company-public"] = {welcome = "company.public-welcome"},
  ["lan-router"] = {welcome = "lan.status"},
  ["access-terminal"] = {welcome = "service.notice"},
  ["fixed-notice"] = {welcome = "service.notice"},
  introversion = {welcome = "introversion.public-welcome", topic = true},
  andromeda = {welcome = "andromeda.public-welcome", topic = true},
}

for site, forms in pairs(public_services) do
  defaults[site] = forms.topic and "public-welcome" or forms.welcome or forms.menu
end

local function resolve_public(forms, requested)
  if forms.menu and (requested == "public-menu" or requested == forms.menu) then
    return "public-service", forms.menu, "public-menu"
  end
  if forms.welcome and (requested == "public-welcome" or requested == forms.welcome) then
    local operation = requested == "public-welcome" and forms.topic and requested or forms.welcome
    return "public-service", operation, "public-welcome"
  end
end

local exact = {
  ["gateway.links"] = {"links", "links"},
  ["phone.call"] = {"timed-form", "call"},
}
local page_suffix = {
  about = {"public-server", "about"},
  menu = {"public-server", "menu"},
  challenges = {"challenges", "challenges"},
  password = {"password", "password"},
  welcome = {"computer", "welcome"},
  userid = {"computer", "userid"},
}

local function canonical(site, requested)
  if requested == "links" and site == "gateway" then return defaults.gateway end
  if requested == "call" and site == "phone" then return defaults.phone end
  if page_suffix[requested] then return site .. "." .. requested end
  return requested
end

local function resolve(site, requested, legacy_challenges)
  local forms = public_services[site]
  if forms then return resolve_public(forms, requested) end

  local operation = canonical(site, requested)
  local adapter = exact[operation]
  if not adapter then
    local prefix = site .. "."
    if operation:sub(1, #prefix) ~= prefix then return end
    adapter = page_suffix[operation:sub(#prefix + 1)]
  end
  if not adapter then return end
  if operation == "mainframe.challenges" and (legacy_challenges or requested == "challenges") then
    operation = "challenges"
  end
  return adapter[1], operation, adapter[2]
end

local function public_form(site, phase)
  local forms = public_services[site]
  local operation = forms and forms[phase]
  return type(operation) == "string" and operation or ""
end

return {defaults = defaults, resolve = resolve, public_form = public_form}
