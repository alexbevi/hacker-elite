-- SPDX-License-Identifier: GPL-3.0-or-later

local function start(running, started)
  return running and not started
end

return {start = start}
