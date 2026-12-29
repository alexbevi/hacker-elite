-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "world.membership-fee"
  local count = host.prepare_actor_account_effects(rule)
  for _ = 1, count do
    host.apply_actor_account_effect()
  end
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
