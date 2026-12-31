-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(width, height)
  host.reserve(0, 0, width, height)
  host.reserve(-width, -height, width * 3, height * 3)
  return nil
end

return { compose = compose }
