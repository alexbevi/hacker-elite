-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(_, width, height)
  host.bar(0, height - 15, math.min(width, 500), 15, 10, 2, 10, 15, 50)
  return "form"
end

return { compose = compose }
