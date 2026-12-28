-- SPDX-License-Identifier: GPL-3.0-or-later

local function placement(phase, selected, speed, analysis_visible)
  if selected and speed > 0 then return "follow" end
  if analysis_visible or phase == "idle" then return "fixed" end
  return "hidden"
end

return {placement = placement}
