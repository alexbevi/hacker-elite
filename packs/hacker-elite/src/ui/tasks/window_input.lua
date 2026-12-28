-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(_slot, _kind, _modal, ...)
  local candidates = {}
  for index = 1, select("#", ...) do
    candidates[index] = tostring(index)
  end
  return table.concat(candidates, " ")
end

return {order = order}
