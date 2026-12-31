-- SPDX-License-Identifier: GPL-3.0-or-later

local function ready(speed, elapsed, delay)
  return speed > 0 and elapsed >= delay
end

return { ready = ready }
