-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).board_housekeeping_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "missions.expire"
  effects.apply(function() host.prepare_board_housekeeping(rule) end)
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
