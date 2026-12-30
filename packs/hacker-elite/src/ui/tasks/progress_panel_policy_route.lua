-- SPDX-License-Identifier: GPL-3.0-or-later

local policies = {
  LAN_Scan = "hacker-elite:lan-tool-progress",
  LAN_Probe = "hacker-elite:lan-tool-progress",
  LAN_Spoof = "hacker-elite:lan-tool-progress",
  LAN_Force = "hacker-elite:lan-tool-progress",
  Proxy_Disable = "hacker-elite:security-disable-progress",
  Firewall_Disable = "hacker-elite:security-disable-progress",
  Decypher = "hacker-elite:decypher-progress",
}

local function handle(program)
  local target = assert(policies[program], "Unknown progress panel program")
  return target
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
