-- SPDX-License-Identifier: GPL-3.0-or-later

local function released()
  return host.outbreak_marker() ~= 0 or host.scene_marker() ~= 0
end

return {released = released}
