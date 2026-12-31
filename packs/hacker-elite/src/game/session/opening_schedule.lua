-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare(campaign_available)
  host.prepare_interest_deadline()
  host.prepare_notifications()
  if campaign_available then
    host.prepare_campaign("hacker-elite:world.plot-opening")
  end
  host.seed_authored_opening_events()
  return nil
end

return {prepare = prepare}
