-- SPDX-License-Identifier: GPL-3.0-or-later

local function motion()
  host.motion(1000, 3, 0)
  return nil
end

return {motion = motion}
