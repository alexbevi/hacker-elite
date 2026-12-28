-- SPDX-License-Identifier: GPL-3.0-or-later

local function initial(capability, _phase, layout_recipe)
  if layout_recipe ~= "" then return layout_recipe end
  if capability == "file-copier" then return "status.source" end
  return "status.target"
end

return {initial = initial}
