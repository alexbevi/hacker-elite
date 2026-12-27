-- SPDX-License-Identifier: GPL-3.0-or-later

local function advance(remaining, units, present, connected)
  if units == 0 then return "idle" end
  if not present then return "lost-slot" end
  if not connected then return "disconnected" end
  if units < remaining then return "working" end
  return "apply"
end

return {
  commit = function() return 2 end,
  advance = advance,
}
