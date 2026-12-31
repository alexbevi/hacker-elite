-- SPDX-License-Identifier: GPL-3.0-or-later

local expiry = (...).assignment_expiry

local function accepts(payload)
  local id = tonumber(payload)
  return math.type(id) == "integer" and id > 0 and id <= 0xffffffff and tostring(id) == payload
end

local function approved()
  return host.assignment_present() and host.select_assignment_expiry("missions.deadline")
end

local function dispatch()
  expiry.apply(approved, host.expire_assignment)
  return nil
end

return { accepts = accepts, dispatch = dispatch }
