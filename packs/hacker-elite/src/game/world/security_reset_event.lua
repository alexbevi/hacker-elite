-- SPDX-License-Identifier: GPL-3.0-or-later

local rule = (...).security_reset_policy.rule

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.select_security_reset(rule)
  host.complete_security_reset()
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
