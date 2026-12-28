-- SPDX-License-Identifier: GPL-3.0-or-later

local function dispatch(pending)
  for index = 1, pending do
    host.visit(index)
  end
  return nil
end

return {dispatch = dispatch}
