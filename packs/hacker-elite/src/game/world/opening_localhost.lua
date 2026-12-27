-- SPDX-License-Identifier: GPL-3.0-or-later

local position = {x = 284, y = 73}

local function coordinate(_, axis)
  return position[axis]
end

return {coordinate = coordinate}
