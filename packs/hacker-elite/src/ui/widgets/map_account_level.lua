-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(count)
  local selected, lowest = 0, nil
  for i = 1, count do
    local level = host.level(i)
    if level ~= -1 and (lowest == nil or level < lowest) then
      selected, lowest = i, level
    end
  end
  return selected
end

return { select = select }
