-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = table.concat({
  "remote", "view-errors", "shell", "bank-menu", "bank-account",
  "local-before-layout", "gateway-layout", "local-after-layout", "links",
  "public-form", "raise-overlays",
}, " ")

local function order()
  return operations
end

return {order = order}
