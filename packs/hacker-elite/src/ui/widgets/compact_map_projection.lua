-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(world_width, world_height)
  host.extent(world_width, world_height)
  return nil
end

return { compose = compose }
