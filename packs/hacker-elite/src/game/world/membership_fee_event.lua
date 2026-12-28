-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local effects = host.prepare_membership_fee()
  for _ = 1, effects do
    host.apply_membership_fee_effect()
  end
  host.reschedule(host.event_deadline("world.membership-fee"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
