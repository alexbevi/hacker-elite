-- SPDX-License-Identifier: GPL-3.0-or-later

local expiry = (...).assignment_expiry

local function run()
  expiry.apply(host.expiry_allowed, host.expire_assignment)
  return nil
end

return {run = run}
