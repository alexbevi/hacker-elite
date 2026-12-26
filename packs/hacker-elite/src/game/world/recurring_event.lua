-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.apply()
  host.reschedule(host.next_deadline())
  return nil
end

return { accepts = accepts, dispatch = dispatch }
