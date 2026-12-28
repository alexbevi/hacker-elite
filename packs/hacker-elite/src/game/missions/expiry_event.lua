-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.apply_board_housekeeping("missions.expire")
  host.reschedule(host.event_deadline("missions.expire"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
