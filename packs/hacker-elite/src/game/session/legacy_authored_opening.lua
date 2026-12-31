-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.seed_authored_opening_events()
  return nil
end

return {run = run}
