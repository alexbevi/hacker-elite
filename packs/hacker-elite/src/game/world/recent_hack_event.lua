-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch(_, deadline)
  host.update_recent_hacks()
  host.reschedule(host.recent_hack_deadline(deadline))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
