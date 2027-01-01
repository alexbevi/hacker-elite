-- SPDX-License-Identifier: GPL-3.0-or-later
local function select(queue_changed)
  return queue_changed and "selected" or ""
end

return {select = select}
