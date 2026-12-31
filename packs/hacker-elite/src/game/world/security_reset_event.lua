-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).security_reset_effects
local rule = (...).security_reset_policy.rule

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  effects.sweep(function() host.select_security_reset(rule) end)
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
