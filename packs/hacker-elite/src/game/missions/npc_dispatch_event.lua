-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).npc_dispatch_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "missions.npc-dispatch"
  effects.dispatch(function() return host.select_npc_dispatch(rule) end,
    function() host.queue_npc_attempt("npc-attempt") end)
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
