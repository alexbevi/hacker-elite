-- SPDX-License-Identifier: GPL-3.0-or-later

local defaults = {
  target = "status.target",
  editing = "status.edit",
  working = "status.working",
  finished = "status.finished",
}

local function caption(_previous, phase, layout_recipe)
  if layout_recipe ~= "" then return layout_recipe end
  return defaults[phase]
end

return {caption = caption}
