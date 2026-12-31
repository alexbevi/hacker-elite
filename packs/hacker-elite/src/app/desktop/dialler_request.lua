-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, available)
  return available and "dial" or "unavailable"
end

return {handle = handle}
