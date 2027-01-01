-- SPDX-License-Identifier: GPL-3.0-or-later

local presets = {
  {6, 7, 11},
  {7, 8, 12},
  {8, 9, 13},
}

local function select(preset)
  host.points(table.unpack(assert(presets[preset + 1])))
  return nil
end

return {select = select}
