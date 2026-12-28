-- SPDX-License-Identifier: GPL-3.0-or-later

local function allow(_, world_pending, terminal)
  return not (world_pending or terminal)
end

return {allow = allow}
