-- SPDX-License-Identifier: GPL-3.0-or-later
local imports = ...
local remote = imports.remote

local function button(id, key, y)
  host.text(id, remote.menu .. key, "button", imports.metrics.x, y, 200, 32, id, "")
end

return { button = button, remote = remote }
