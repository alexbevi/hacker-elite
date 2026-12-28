-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "world.security-reset"
  host.select_security_reset(rule)
  host.complete_security_reset()
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
