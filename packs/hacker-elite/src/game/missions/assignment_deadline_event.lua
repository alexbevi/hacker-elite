-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  local id = tonumber(payload)
  return math.type(id) == "integer" and id > 0 and id <= 0xffffffff and tostring(id) == payload
end

local function dispatch()
  if not host.assignment_present() then return nil end
  if host.select_assignment_expiry("missions.deadline") then host.expire_assignment() end
  return nil
end

return { accepts = accepts, dispatch = dispatch }
