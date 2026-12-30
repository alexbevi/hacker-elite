-- SPDX-License-Identifier: GPL-3.0-or-later
local dialler = (...).dialler

local function new_sequence()
  local address, cursor

  local function compose(number)
    address, cursor = number, 1
    dialler.cache()
    dialler.prepare(100, 100)
    host.group_show()
    host.wait(dialler.interval)
    return false
  end

  local function advance()
    local next_cursor = dialler.advance(address, cursor)
    if next_cursor == nil then return true end
    cursor = tonumber(next_cursor)
    return false
  end

  return {open = function() return true end, compose = compose, handle = advance}
end

return new_sequence()
