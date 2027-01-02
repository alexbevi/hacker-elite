-- SPDX-License-Identifier: GPL-3.0-or-later

local disabler = {
  captions = {"success", "failed"},
  reveal = 50,
  updater = "hacker-elite:security-disable-progress",
  effects = "extended require-width",
}
local lan = {
  captions = {"scanning", "links", "finished", "failed", "unavailable"},
  reveal = 0,
  updater = "hacker-elite:lan-tool-progress",
  sampling = "absolute",
  effects = "motion sound",
}
local decypher = {
  captions = {"working"},
  reveal = 50,
  updater = "hacker-elite:decypher-progress",
  sampling = "float-rate",
  effects = "extended motion",
}

local programs = {
  Proxy_Disable = {kind = "proxy-disable", controls = "proxydisable", primary = "start", style = disabler},
  Firewall_Disable = {kind = "firewall-disable", controls = "firewalldisable", primary = "start", style = disabler},
  LAN_Scan = {kind = "lan-scan", controls = "lanscan", primary = "start", style = lan},
  LAN_Probe = {kind = "lan-probe", controls = "lanprobe", primary = "select", node = true, style = lan},
  LAN_Spoof = {kind = "lan-spoof", controls = "lanspoof", primary = "select", node = true, style = lan},
  LAN_Force = {kind = "lan-force", controls = "lanforce", primary = "select", node = true, style = lan},
  Decypher = {kind = "decypher", controls = "decypher", primary = "select", style = decypher},
}

local keys = {}
for program, definition in pairs(programs) do
  keys[definition.kind] = program
end

local function select_program(kind)
  return keys[kind] or ""
end

local function definition(program)
  return assert(programs[program], "Unknown progress panel program")
end

return {select = select_program, get = definition}
