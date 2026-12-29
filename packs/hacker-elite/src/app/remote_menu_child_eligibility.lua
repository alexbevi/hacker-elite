-- SPDX-License-Identifier: GPL-3.0-or-later
local function eligible(child, site, admin)
  if child == "administration-menu" then
    return not admin
  end
  if child == "security" then
    return site == "criminal" or admin
  end
  return true
end

local function handle(site, admin, operation, ...)
  local result = {}
  for _, child in ipairs({...}) do
    if eligible(child, site, admin) then
      result[#result + 1] = child
    end
  end
  return table.concat(result, " ")
end

return {handle = handle}
