-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).npc_attempt_effects

local function accepts(investigator)
  local size = #investigator
  if size == 0 or size > 127 or not utf8.len(investigator) then
    return false
  end
  for index = 1, size do
    if string.byte(investigator, index) == 0 then return false end
  end
  return true
end

local function dispatch()
  return effects.dispatch(function()
    return host.select_npc_attempt_rules("missions.npc-attempt", "missions.npc-attempt-queue")
  end)
end

return { accepts = accepts, dispatch = dispatch }
