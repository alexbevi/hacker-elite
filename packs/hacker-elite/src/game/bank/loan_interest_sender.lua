-- SPDX-License-Identifier: GPL-3.0-or-later

local function source(has_saved_name)
  return has_saved_name and "saved" or "initializer"
end

return { source = source }
