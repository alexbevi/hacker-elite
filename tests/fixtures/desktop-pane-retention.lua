-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, snapshot)
  if snapshot == "gateway-hardware" then return "draft" end
  if snapshot == "gateway-files" then return "memory" end
  return "discard"
end

return {handle = handle}
