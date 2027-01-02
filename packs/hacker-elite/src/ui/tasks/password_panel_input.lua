-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(focus_released, close_released)
  if close_released then return "close" end
  if focus_released then return "focus" end
  return ""
end

return {select = select}
