-- SPDX-License-Identifier: GPL-3.0-or-later
-- Catalogue and branch order recovered in docs/evidence/software-market.md.
local products = {
  {id = "decrypter", title = "Decrypter", category = 4, upgrade = "", versions = {
    {version = 1, cost = 800, size = 2},
    {version = 2, cost = 1200, size = 2},
    {version = 3, cost = 1600, size = 2},
    {version = 4, cost = 2200, size = 2},
    {version = 5, cost = 3000, size = 3},
    {version = 6, cost = 7000, size = 4},
    {version = 7, cost = 15000, size = 5},
  }},
  {id = "decypher", title = "Decypher", category = 4, upgrade = "", versions = {
    {version = 1, cost = 3000, size = 2},
    {version = 2, cost = 5000, size = 2},
    {version = 3, cost = 8000, size = 2},
  }},
  {id = "dictionary-hacker", title = "Dictionary_Hacker", category = 4, upgrade = "", versions = {
    {version = 1, cost = 1000, size = 4},
  }},
  {id = "file-copier", title = "File_Copier", category = 1, upgrade = "", versions = {
    {version = 1, cost = 100, size = 1},
  }},
  {id = "file-deleter", title = "File_Deleter", category = 1, upgrade = "", versions = {
    {version = 1, cost = 100, size = 1},
  }},
  {id = "defrag", title = "Defrag", category = 1, upgrade = "", versions = {
    {version = 1, cost = 5000, size = 2},
  }},
  {id = "firewall-bypass", title = "Firewall_Bypass", category = 5, upgrade = "", versions = {
    {version = 1, cost = 3000, size = 1},
    {version = 2, cost = 4000, size = 1},
    {version = 3, cost = 6000, size = 1},
    {version = 4, cost = 8000, size = 1},
    {version = 5, cost = 10000, size = 1},
  }},
  {id = "firewall-disable", title = "Firewall_Disable", category = 3, upgrade = "", versions = {
    {version = 1, cost = 2000, size = 1},
    {version = 2, cost = 3000, size = 1},
    {version = 3, cost = 4000, size = 1},
    {version = 4, cost = 6000, size = 2},
    {version = 5, cost = 8000, size = 3},
  }},
  {id = "hud-connectionanalysis", title = "HUD_ConnectionAnalysis", category = 9, upgrade = "HUD_ConnectionAnalysis", versions = {
    {version = 1, cost = 20000, size = 3},
  }},
  {id = "hud-irc-client", title = "HUD_IRC-Client", category = 9, upgrade = "HUD_IRC-Client", versions = {
    {version = 1, cost = 4000, size = 2},
  }},
  {id = "hud-mapshowtrace", title = "HUD_MapShowTrace", category = 9, upgrade = "HUD_MapShowTrace", versions = {
    {version = 1, cost = 5000, size = 1},
  }},
  {id = "hud-lanview", title = "HUD_LANView", category = 9, upgrade = "HUD_LANView", versions = {
    {version = 1, cost = 50000, size = 5},
  }},
  {id = "ip-lookup", title = "IP_Lookup", category = 10, upgrade = "", versions = {
    {version = 1, cost = 500, size = 1},
  }},
  {id = "ip-probe", title = "IP_Probe", category = 10, upgrade = "", versions = {
    {version = 1, cost = 2000, size = 3},
    {version = 2, cost = 4000, size = 3},
    {version = 3, cost = 5000, size = 3},
  }},
  {id = "lan-probe", title = "LAN_Probe", category = 6, upgrade = "", versions = {
    {version = 1, cost = 15000, size = 3},
    {version = 2, cost = 20000, size = 3},
    {version = 3, cost = 30000, size = 4},
  }},
  {id = "lan-scan", title = "LAN_Scan", category = 6, upgrade = "", versions = {
    {version = 1, cost = 10000, size = 2},
    {version = 2, cost = 15000, size = 2},
    {version = 3, cost = 25000, size = 2},
  }},
  {id = "lan-spoof", title = "LAN_Spoof", category = 6, upgrade = "", versions = {
    {version = 1, cost = 20000, size = 2},
    {version = 2, cost = 30000, size = 3},
    {version = 3, cost = 45000, size = 5},
  }},
  {id = "lan-force", title = "LAN_Force", category = 6, upgrade = "", versions = {
    {version = 1, cost = 15000, size = 2},
    {version = 2, cost = 20000, size = 3},
    {version = 3, cost = 25000, size = 4},
  }},
  {id = "log-deleter", title = "Log_Deleter", category = 3, upgrade = "", versions = {
    {version = 1, cost = 500, size = 1},
    {version = 2, cost = 1000, size = 1},
    {version = 3, cost = 2000, size = 1},
    {version = 4, cost = 4000, size = 1},
  }},
  {id = "log-modifier", title = "Log_Modifier", category = 3, upgrade = "", versions = {
    {version = 1, cost = 4000, size = 2},
    {version = 2, cost = 6000, size = 2},
  }},
  {id = "log-undeleter", title = "Log_UnDeleter", category = 3, upgrade = "", versions = {
    {version = 1, cost = 5000, size = 1},
  }},
  {id = "monitor-bypass", title = "Monitor_Bypass", category = 5, upgrade = "", versions = {
    {version = 1, cost = 10000, size = 1},
    {version = 2, cost = 12000, size = 1},
    {version = 3, cost = 16000, size = 1},
    {version = 4, cost = 20000, size = 1},
    {version = 5, cost = 25000, size = 1},
  }},
  {id = "password-breaker", title = "Password_Breaker", category = 4, upgrade = "", versions = {
    {version = 1, cost = 1500, size = 2},
  }},
  {id = "proxy-bypass", title = "Proxy_Bypass", category = 5, upgrade = "", versions = {
    {version = 1, cost = 6000, size = 1},
    {version = 2, cost = 8000, size = 1},
    {version = 3, cost = 12000, size = 1},
    {version = 4, cost = 16000, size = 1},
    {version = 5, cost = 20000, size = 1},
  }},
  {id = "proxy-disable", title = "Proxy_Disable", category = 3, upgrade = "", versions = {
    {version = 1, cost = 3000, size = 1},
    {version = 2, cost = 4000, size = 1},
    {version = 3, cost = 6000, size = 1},
    {version = 4, cost = 8000, size = 2},
    {version = 5, cost = 10000, size = 3},
  }},
  {id = "trace-tracker", title = "Trace_Tracker", category = 3, upgrade = "", versions = {
    {version = 1, cost = 300, size = 1},
    {version = 2, cost = 600, size = 1},
    {version = 3, cost = 1400, size = 2},
    {version = 4, cost = 2500, size = 3},
  }},
  {id = "voice-analyser", title = "Voice_Analyser", category = 10, upgrade = "", versions = {
    {version = 1, cost = 5000, size = 4},
    {version = 2, cost = 10000, size = 5},
  }},
}
local offers = {}
for _, product in ipairs(products) do offers[product.id] = product end

local function decision(product, price, balance, can_place, analysis, lan)
  if can_place or product.upgrade ~= "" then
    if price <= balance then
      if product.category == 5 and not analysis then return "connection-analysis" end
      if product.category == 6 and not lan then return "lan-view" end
      return "purchased"
    end
    if can_place then return "credits" end
  end
  return "memory"
end

return {
  catalogue = function()
    host.charge_description("org.hackerelite.base:software.market.charge.description")
    for _, product in ipairs(products) do
      local key = "org.hackerelite.base:software.market.product." .. product.id
      host.product(product.id, product.title, product.category, key .. ".name", product.upgrade)
      for _, version in ipairs(product.versions) do
        host.version(product.id, version.version, version.cost, version.size,
                     key .. ".description.v" .. version.version)
      end
    end
    return nil
  end,
  purchase = function(id, version, balance, can_place, analysis, lan)
    local product = assert(offers[id])
    local selected
    for _, value in ipairs(product.versions) do
      if value.version == version then selected = value; break end
    end
    assert(selected)
    return decision(product, selected.cost, balance, can_place, analysis, lan)
  end,
  quote = function(id, version, balance, can_place, price)
    local product = assert(offers[id])
    host.price(price)
    return decision(product, price, balance, can_place,
                    host.owns_upgrade("HUD_ConnectionAnalysis"), host.owns_upgrade("HUD_LANView"))
  end,
}
