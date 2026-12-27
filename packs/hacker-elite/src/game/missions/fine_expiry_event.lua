-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  for _ = 1, host.prepare_fine_expiry() do
    host.schedule_fine_followup()
    host.remove_expired_fine()
  end
  host.reschedule(host.fine_expiry_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
