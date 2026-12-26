-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  local id = tonumber(payload)
  return math.type(id) == "integer" and id > 0 and id <= 0xffffffff and tostring(id) == payload
end

local function dispatch()
  host.apply()
  return nil
end

return { accepts = accepts, dispatch = dispatch }
