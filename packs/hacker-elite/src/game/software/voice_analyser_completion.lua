-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(_, now, deadline)
  return deadline > 0 and deadline < now and "complete" or "hold"
end

return {choose = choose}
