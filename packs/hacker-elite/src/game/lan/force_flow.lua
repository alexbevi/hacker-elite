-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(required, completed, version, locked, dormant)
  if completed < required then return "continue" end
  if not host.succeeds() then return "failed" end
  return dormant and "succeeded-alert" or "succeeded"
end

return { choose = choose }
