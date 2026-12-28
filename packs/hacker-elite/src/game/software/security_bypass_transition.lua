-- SPDX-License-Identifier: GPL-3.0-or-later

local function toggle(_kind, phase)
  if phase == "active" then return "pause" end
  if phase == "paused" then return "resume" end
  return ""
end

return {toggle = toggle}
