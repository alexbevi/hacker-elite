-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose(...)
  local order = {...}
  for index, current in ipairs(order) do
    host.next_type(current, order[index % #order + 1])
  end
  return "type-cycle"
end

return {open = empty, handle = empty, compose = compose}
