-- SPDX-License-Identifier: GPL-3.0-or-later

local function redraw(screen, animation, live, connected, remote_on_demand, inspection, task_windows)
  if screen == "login" then return animation end
  if screen ~= "desktop" then return true end
  return animation or not live or (connected and not remote_on_demand) or inspection or task_windows
end

return {redraw = redraw}
