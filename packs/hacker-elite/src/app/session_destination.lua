-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(boot_complete)
  return boot_complete and "desktop" or "boot:gateway.startup"
end

return {handle = handle}
