-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.dispatch_npc_mission()
  host.reschedule(host.npc_dispatch_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
