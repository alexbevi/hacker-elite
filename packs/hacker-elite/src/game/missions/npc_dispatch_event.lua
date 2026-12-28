-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "missions.npc-dispatch"
  if host.select_npc_dispatch(rule) then
    host.queue_npc_dispatch_attempt()
  end
  host.complete_npc_dispatch()
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
