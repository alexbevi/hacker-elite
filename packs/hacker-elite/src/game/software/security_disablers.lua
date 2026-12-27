-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Firewall_Disable = "firewall-disable",
  Proxy_Disable = "proxy-disable",
}

local function select(title)
  return capabilities[title] or "legacy"
end

return {select = select}
