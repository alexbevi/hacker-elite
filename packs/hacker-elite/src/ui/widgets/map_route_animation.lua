-- SPDX-License-Identifier: GPL-3.0-or-later
local function advance(phase, elapsed, interval, running, count)
  if not running or elapsed <= interval then return -1 end
  return (phase + 1) % count
end

return { advance = advance }
