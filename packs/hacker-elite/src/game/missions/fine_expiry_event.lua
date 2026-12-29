-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "missions.fine-expiry"
  for _ = 1, host.select_fine_expiry(rule) do
    host.select_fine_followup("missions.fine-failure")
    host.remove_expired_fine()
  end
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
