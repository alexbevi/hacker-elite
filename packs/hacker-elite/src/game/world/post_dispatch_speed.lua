-- SPDX-License-Identifier: GPL-3.0-or-later
local function select_speed(speed, terminal)
  if terminal then return 0 end
  return speed
end

return { select_speed = select_speed }
