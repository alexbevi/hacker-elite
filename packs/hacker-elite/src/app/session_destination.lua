-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(boot_complete, resuming, retrying)
  return boot_complete and "desktop" or "boot"
end

return {handle = handle}
