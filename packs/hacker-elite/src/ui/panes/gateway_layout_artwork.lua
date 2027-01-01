-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(image_index, saved_stem)
  if saved_stem ~= "" then return saved_stem end
  return "gateway" .. image_index
end

return {select = select}
