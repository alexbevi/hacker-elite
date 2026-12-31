-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).fine_expiry_effects

local function run()
  effects.apply(host.prepare_fine_expiry, host.schedule_fine_followup)
  return nil
end

return {run = run}
