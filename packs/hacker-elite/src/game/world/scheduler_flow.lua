-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.dispatch_batch()
  if host.follow_up_requested() then
    host.dispatch_batch()
  end
  return nil
end

return { run = run }
