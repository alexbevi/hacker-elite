-- SPDX-License-Identifier: GPL-3.0-or-later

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

local function dispatch(investigator)
  local consume = host.prepare_npc_attempt(investigator)
  host.complete_npc_attempt(consume)
  return nil
end

return { accepts = accepts, dispatch = dispatch }
