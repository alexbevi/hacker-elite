-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  if host.prepare_npc_dispatch() then
    host.queue_npc_dispatch_attempt()
  end
  host.complete_npc_dispatch()
  host.reschedule(host.event_deadline("missions.npc-dispatch"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
