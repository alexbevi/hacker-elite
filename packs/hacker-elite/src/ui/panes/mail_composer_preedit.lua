-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(key)
  if key == "Escape" then return "cancel" end
  if key == "Tab" then return "cancel-and-deliver" end
  return "hold"
end

return {handle = handle}
