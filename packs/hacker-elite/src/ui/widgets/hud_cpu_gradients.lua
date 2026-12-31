-- SPDX-License-Identifier: GPL-3.0-or-later

local function normal(slot, width, height)
  host.gradient(slot, width, height, 0.0, 0.0, 0.7, 0.0, 0.0, 0.4)
end

local function compose()
  normal("scale", 100, 5)
  normal("arrow-normal", 10, 10)
  host.gradient("arrow-highlighted", 10, 10, 0.5, 0.5, 1.0, 0.2, 0.2, 0.9)
  host.gradient("arrow-pressed", 10, 10, 0.7, 0.7, 1.0, 0.5, 0.5, 1.0)
  return nil
end

return { compose = compose }
