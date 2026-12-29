-- SPDX-License-Identifier: GPL-3.0-or-later

local function pickup(source_bound, finished, resetting)
  return not source_bound or finished or resetting
end

local function select_pickup(source_bound, finished, resetting, retired, eligible)
  return not retired and eligible and pickup(source_bound, finished, resetting)
end

return { pickup = pickup, select_pickup = select_pickup }
