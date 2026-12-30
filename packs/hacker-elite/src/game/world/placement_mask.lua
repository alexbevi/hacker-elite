-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_mask(defcon)
  if defcon then return "graphics/worldmaplarge_mask_defcon.tif" end
  return "graphics/worldmaplarge_mask_new.tif"
end

return {select = select_mask}
