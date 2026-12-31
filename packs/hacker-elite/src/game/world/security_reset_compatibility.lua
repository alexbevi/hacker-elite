-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("world.security-reset")
  return nil
end

return {select = select}
