-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  host.halo(3, 2000, 1000, 0.85, 1.0, 1.0, 0.5, 0.0, 0.0, 0.0)
  return nil
end

return { compose = compose }
