-- SPDX-License-Identifier: GPL-3.0-or-later

local function ready(speed, elapsed, delay, first, while_paused)
  return (speed > 0 or while_paused == true) and (first == true or elapsed >= delay)
end

return { ready = ready }
