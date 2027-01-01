-- SPDX-License-Identifier: GPL-3.0-or-later
local function restore(offset, group, capacity)
  host.viewport(math.max(0, math.min(offset, capacity)), group)
  return nil
end

return {restore = restore}
