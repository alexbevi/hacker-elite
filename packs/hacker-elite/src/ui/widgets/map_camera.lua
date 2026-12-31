-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  host.camera(594, 315, 1.0, 4.0)
  return nil
end

return { compose = compose }
