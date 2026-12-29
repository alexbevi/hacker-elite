-- SPDX-License-Identifier: GPL-3.0-or-later

local function close(entry)
  return entry == "menus" or entry == "connected-checkpoint"
end

return {close = close}
