-- SPDX-License-Identifier: GPL-3.0-or-later
local function value(field)
  return host.number(0, field)
end

local function bandwidth()
  return math.min(value("modem"), value("bandwidth"))
end

return { value = value, bandwidth = bandwidth }
