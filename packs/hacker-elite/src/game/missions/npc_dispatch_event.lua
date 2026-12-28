-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  if host.prepare_npc_dispatch() then
    host.queue_npc_dispatch_attempt()
  end
  host.complete_npc_dispatch()
  host.reschedule(host.npc_dispatch_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
