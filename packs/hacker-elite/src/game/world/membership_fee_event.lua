-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).actor_account_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "world.membership-fee"
  effects.apply(function() return host.prepare_actor_account_effects(rule) end)
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
