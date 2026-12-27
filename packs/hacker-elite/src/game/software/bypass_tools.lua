-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Proxy_Bypass = "proxy-bypass",
  Firewall_Bypass = "firewall-bypass",
  Monitor_Bypass = "monitor-bypass",
}

local function select(title)
  return capabilities[title] or "legacy"
end

return {select = select}
