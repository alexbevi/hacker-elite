-- SPDX-License-Identifier: GPL-3.0-or-later
local function format(key, tenths)
  host.integer_arg("ghz", tenths // 10)
  host.integer_arg("tenth", tenths % 10)
  return host.format(key)
end

return {format = format}
