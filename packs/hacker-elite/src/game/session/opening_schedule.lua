-- SPDX-License-Identifier: GPL-3.0-or-later

local campaign_initializer = "hacker-elite:world.plot-opening"

local function prepare(campaign_available)
  host.prepare_interest_deadline()
  host.prepare_notifications()
  if campaign_available then
    host.prepare_campaign(campaign_initializer)
  end
  host.seed_authored_opening_events()
  return nil
end

local function select_initializer()
  host.bind(campaign_initializer)
  return nil
end

return {prepare = prepare, select = select_initializer}
