-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("missions.fine-failure")
  return nil
end

return {select = select}
