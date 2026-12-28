-- SPDX-License-Identifier: GPL-3.0-or-later

local function progress(_previous, _phase, _previous_completed, required)
  if required > 0 then return "update" end
  return "reset"
end

return {progress = progress}
