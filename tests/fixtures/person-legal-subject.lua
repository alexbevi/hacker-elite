-- SPDX-License-Identifier: GPL-3.0-or-later

local function is_player(name, registered_name)
  assert(name ~= "Unresolved warning" and registered_name == "Agent")
  return true
end

return {is_player = is_player}
