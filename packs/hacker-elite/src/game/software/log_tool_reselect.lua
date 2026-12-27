-- SPDX-License-Identifier: GPL-3.0-or-later

local function pickup(source_bound, finished, resetting)
  return not source_bound or finished or resetting
end

return { pickup = pickup }
