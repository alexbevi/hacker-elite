-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_definition(preferred)
  for index = 1, host.definition_count() do
    if host.definition_name(index) == preferred then return index end
  end
  return 1
end

return { select = select_definition }
