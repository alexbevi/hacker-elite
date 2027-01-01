-- SPDX-License-Identifier: GPL-3.0-or-later

local function stem(image_index, saved_stem, thumbnail)
  if saved_stem == "" then
    return (thumbnail and "gateway_t" or "gateway") .. image_index
  end
  return thumbnail and saved_stem .. "_t" or saved_stem
end

return {stem = stem}
