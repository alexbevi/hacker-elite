-- SPDX-License-Identifier: GPL-3.0-or-later
local function picture(id, path, x, y, width, height, action, tip)
  local normal = path .. ".tif"
  local button = action and action ~= "inspect"
  local hover = button and path .. "_h.tif" or normal
  local pressed = button and path .. "_c.tif" or normal
  host.image(id, normal, hover, pressed, x, y, width, height, 85, action or "", tip or "")
  host.fit_image()
  host.blend_image()
end

local function logo()
  picture("mainmenu_background", "mainmenu/uplinklogo", 342, 75, 425, 60)
end

local function return_button(id)
  picture(id, "mainmenu/exitgame", 984, 728, 32, 32, "return", "hacker-elite:obituary.return.tooltip")
end

return { picture = picture, logo = logo, return_button = return_button }
