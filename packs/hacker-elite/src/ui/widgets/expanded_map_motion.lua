-- SPDX-License-Identifier: GPL-3.0-or-later

local layout, pan, route = 1, 2, 4

local function select(running, has_pointer)
  if not running then return 0 end
  return layout | route | (has_pointer and pan or 0)
end

return { select = select }
