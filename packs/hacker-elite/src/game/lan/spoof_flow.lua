-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(required, completed, units)
  local work = math.min(completed + units, required)
  host.set_completed(work)
  if work < required then return "continue" end
  return host.succeeds() and "succeeded" or "failed"
end

return { choose = choose }
