-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  local effects = host.prepare_membership_fee()
  for _ = 1, effects do
    host.apply_membership_fee_effect()
  end
  host.reschedule(host.membership_fee_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
