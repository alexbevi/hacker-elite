-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("campaign_follows_notifications", "hacker-elite:session.opening-schedule", "")
  host.test("legacy_seeds_authored_events", "hacker-elite:session.legacy-authored-opening", "")
  return nil
end

local function campaign_follows_notifications()
  host.expect_call("prepare_interest_deadline")
  host.expect_call("prepare_notifications")
  host.expect_string("prepare_campaign", "hacker-elite:world.plot-opening")
  host.expect_call("seed_authored_opening_events")
  host.prepare(true)

  host.expect_call("prepare_interest_deadline")
  host.expect_call("prepare_notifications")
  host.expect_call("seed_authored_opening_events")
  host.prepare(false)
  return nil
end

local function legacy_seeds_authored_events()
  host.expect_call("seed_authored_opening_events")
  host.run()
  return nil
end

return {
  cases = cases,
  campaign_follows_notifications = campaign_follows_notifications,
  legacy_seeds_authored_events = legacy_seeds_authored_events,
}
