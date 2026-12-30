-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == "v1"
end

local function dispatch()
  host.select_person_legal("world.person-legal")
  return nil
end

return { accepts = accepts, dispatch = dispatch }
