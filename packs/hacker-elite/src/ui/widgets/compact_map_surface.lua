-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(width, height, border, highlight)
  host.image_clip(0, 0, width, height)
  host.route()
  host.border(0, 0, width, height, border, highlight)
  return nil
end

return { compose = compose }
