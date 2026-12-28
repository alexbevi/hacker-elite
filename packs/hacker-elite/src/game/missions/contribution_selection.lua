-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_definitions(count)
  for index = 1, count do host.select_definition(index) end
  return nil
end

return {select = select_definitions}
