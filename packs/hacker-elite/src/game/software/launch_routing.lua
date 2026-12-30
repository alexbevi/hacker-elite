-- SPDX-License-Identifier: GPL-3.0-or-later

local lan_provider = "hacker-elite:software.lan-tools"
local lan_task = {
  ["lan-scan"] = true,
  ["lan-probe"] = true,
  ["lan-spoof"] = true,
  ["lan-force"] = true,
}

local providers = {
  "hacker-elite:software.password-tools",
  "hacker-elite:software.security-disablers",
  lan_provider,
  "hacker-elite:software.tutorial",
  "hacker-elite:software.challenge-tools",
  "hacker-elite:software.log-tools",
  "hacker-elite:software.campaign-programs",
  "hacker-elite:software.gateway-drivers",
  "hacker-elite:software.launch",
  "hacker-elite:software.bypass-tools",
}

local function select()
  local lan_view
  local function has_lan_view()
    if lan_view == nil then lan_view = host.has_gateway_upgrade("HUD_LANView") end
    return lan_view
  end

  for _, provider in ipairs(providers) do
    if provider ~= lan_provider or has_lan_view() then
      local capability = host.select_provider(provider)
      if lan_task[capability] and not has_lan_view() then return "unavailable" end
      if capability ~= "legacy" then return capability end
    end
  end
  return "legacy"
end

return {select = select}
