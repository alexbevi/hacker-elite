-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(capability)
  if capability == "security-bypass" then return "target" end
  return "consume"
end

return {route = route}
