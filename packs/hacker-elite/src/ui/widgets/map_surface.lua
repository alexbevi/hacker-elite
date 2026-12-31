-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(width, height)
  host.image_clip(0, 0, width, height)
  host.border(0, 0, width, height, 0x518ad7)
  return nil
end

return { compose = compose }
