-- SPDX-License-Identifier: GPL-3.0-or-later

local function connection_changed(_kind, phase, _event)
  return phase == "active" or phase == "paused"
end

return {connection_changed = connection_changed}
