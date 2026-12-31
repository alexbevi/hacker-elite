-- SPDX-License-Identifier: GPL-3.0-or-later

local function sweep(prepare)
  prepare()
  host.complete_security_reset()
end

return {sweep = sweep}
