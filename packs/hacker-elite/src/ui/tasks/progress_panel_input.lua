-- SPDX-License-Identifier: GPL-3.0-or-later

local primary = {
  LAN_Scan = "start",
  LAN_Probe = "select",
  LAN_Spoof = "select",
  LAN_Force = "select",
  Proxy_Disable = "start",
  Firewall_Disable = "start",
  Decypher = "select",
}

local function compose(program)
  local command = assert(primary[program], "Unknown progress panel program")
  host.on_release("primary", command)
  host.on_release("close", "close")
  return "input"
end

local function empty()
  return ""
end

return {open = empty, compose = compose, handle = empty}
