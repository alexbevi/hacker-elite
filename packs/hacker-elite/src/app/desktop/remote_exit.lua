-- SPDX-License-Identifier: GPL-3.0-or-later

local routes = {
  menu = "menu",
  disconnect = "disconnect",
}

local function handle(intent)
  return routes[intent] or ""
end

return { handle = handle }
