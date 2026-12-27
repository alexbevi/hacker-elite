-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.collect_membership_fee()
  host.reschedule(host.membership_fee_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
