-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_act, _scene)
  host.bind("world.plot-scene")
  return nil
end

return {select = select}
