-- SPDX-License-Identifier: GPL-3.0-or-later

local handlers = table.concat({
  "development-shortcut", "remote-simulation", "secondary-release", "captured-pointer",
  "file-tool", "ip-lookup", "remote-page", "composer-edit", "public-form",
  "computer-menu", "public-service", "password", "composer-enter",
}, " ")

local function order()
  return handlers
end

return {order = order}
