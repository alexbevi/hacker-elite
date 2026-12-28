-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.prepare_mission_generation()
  host.complete_mission_generation()
  host.reschedule(host.mission_generation_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
