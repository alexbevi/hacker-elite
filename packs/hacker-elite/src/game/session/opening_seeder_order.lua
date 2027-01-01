-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(count)
  local order = {}
  for index = 1, count do order[index] = index end
  table.sort(order, function(a, b) return host.name_compare(a, b) < 0 end)
  for _, index in ipairs(order) do host.visit(index) end
  return nil
end

return {run = run}
