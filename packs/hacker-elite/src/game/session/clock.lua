-- SPDX-License-Identifier: GPL-3.0-or-later

local delay = {1000, 150, 150, 150}
local seconds = {1, 303, 3903, 86583}

local function advance(speed, elapsed, date, head)
  if speed == 0 or elapsed <= delay[speed] then return nil end

  local delta = seconds[speed]
  if speed == 1 or head == 0 or head >= math.min(0xffffffff, date + delta) then
    host.step(delta, 0, 0)
  elseif head < date then
    host.step(1, 0, 1)
  else
    local head_delay = 1
    host.step(head - date + head_delay + 1, head_delay, 1)
  end
  return nil
end

return {advance = advance}
