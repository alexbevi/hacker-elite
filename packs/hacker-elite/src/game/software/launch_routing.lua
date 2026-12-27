-- SPDX-License-Identifier: GPL-3.0-or-later

local providers = {
  {target = "hacker-elite:software.password-tools"},
  {target = "hacker-elite:software.security-disablers"},
  {target = "hacker-elite:software.lan-tools", upgrade = "HUD_LANView"},
  {target = "hacker-elite:software.tutorial"},
  {target = "hacker-elite:software.challenge-tools"},
  {target = "hacker-elite:software.log-tools"},
  {target = "hacker-elite:software.campaign-programs"},
  {target = "hacker-elite:software.gateway-drivers"},
  {target = "hacker-elite:software.launch"},
  {target = "hacker-elite:software.bypass-tools"},
}

local function select()
  for _, provider in ipairs(providers) do
    if not provider.upgrade or host.has_gateway_upgrade(provider.upgrade) then
      local capability = host.select_provider(provider.target)
      if capability ~= "legacy" then return capability end
    end
  end
  return "legacy"
end

return {select = select}
