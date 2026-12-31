-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(_, declared)
  if declared and declared ~= "" then return declared end
  return "title border progress close"
end

return {order = order}
