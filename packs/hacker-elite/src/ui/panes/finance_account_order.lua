-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(count)
  for index = 1, count do
    host.row(index)
  end
  return nil
end

return {order = order}
