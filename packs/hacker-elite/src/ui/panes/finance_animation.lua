-- SPDX-License-Identifier: GPL-3.0-or-later

local function enabled(speed)
  return speed > 0
end

return { enabled = enabled }
