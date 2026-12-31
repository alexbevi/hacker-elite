-- SPDX-License-Identifier: GPL-3.0-or-later

local function complete()
  host.apply_recurring_events()
  host.admit_campaign_scenes()
  host.prepare_pack_simulations()
  return nil
end

return { complete = complete }
