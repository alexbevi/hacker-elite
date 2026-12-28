-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.collect_actor_account_effects("world.membership-fee")
  host.reschedule(host.event_deadline("world.membership-fee"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
