-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("missions.npc-attempt")
  return nil
end

return {select = select}
