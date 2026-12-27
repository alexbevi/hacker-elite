-- SPDX-License-Identifier: GPL-3.0-or-later

local providers = {
  "hacker-elite:software.tutorial",
  "hacker-elite:software.challenge-tools",
  "hacker-elite:software.log-tools",
  "hacker-elite:software.campaign-programs",
  "hacker-elite:software.gateway-drivers",
  "hacker-elite:software.launch",
}

local function select()
  for _, provider in ipairs(providers) do
    local capability = host.select_provider(provider)
    if capability ~= "legacy" then return capability end
  end
  return "legacy"
end

return {select = select}
