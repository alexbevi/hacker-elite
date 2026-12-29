-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local expiry = "missions.fine-expiry"
  for _ = 1, host.select_fine_expiry(expiry) do
    host.select_fine_followup("org.example.fine-dispatch:missions.alternate-followup")
    host.remove_expired_fine()
  end
  host.reschedule(host.event_deadline(expiry))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
