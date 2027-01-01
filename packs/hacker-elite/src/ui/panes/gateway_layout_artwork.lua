-- SPDX-License-Identifier: GPL-3.0-or-later

local artwork = (...).gateway_artwork

local function select(image_index, saved_stem)
  return artwork.stem(image_index, saved_stem, false)
end

return {select = select}
