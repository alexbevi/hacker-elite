-- SPDX-License-Identifier: GPL-3.0-or-later

local function check(reversed)
  local first = host.event_sequence("open-first", "pulse")
  local second = host.event_sequence("open-second", "pulse")
  assert(second - first == (reversed and -1 or 1), "Unexpected saved seeder order")
  return nil
end

local function run(count)
  local order = {}
  for index = 1, count do order[index] = index end
  table.sort(order, function(a, b) return host.name_compare(a, b) > 0 end)
  for _, index in ipairs(order) do host.visit(index) end
  return nil
end

return {check = check, run = run}
