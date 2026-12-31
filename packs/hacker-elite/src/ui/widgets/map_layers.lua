-- SPDX-License-Identifier: GPL-3.0-or-later

local layers = { "surface", "labels", "markers", "route", "details", "controls" }

local function order()
  for _, layer in ipairs(layers) do host.layer(layer) end
  return nil
end

return { order = order }
