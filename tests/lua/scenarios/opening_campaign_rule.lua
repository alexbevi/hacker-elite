-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.empty_storage())
  local failure = host.open("foreign-campaign-opening")
  assert(host.contains(failure, "Unavailable campaign initializer"), failure)
  assert(host.empty_storage())
  failure = host.open("selected-campaign-failure")
  assert(host.contains(failure, "Plot opening failed: org.example.opening-deadlines:world.plot-opening"), failure)
  assert(host.empty_storage())

  failure = host.open("legacy-foreign-campaign-opening")
  assert(host.contains(failure, "Pack policy must belong to the owner or selected provider"), failure)
  assert(host.empty_storage())

  local result = host.open("legacy-selected-campaign-opening")
  assert(result == "", result)
  assert(host.campaign_program_version("survey") == 2.5)
  assert(host.scene_sequence(7, 4, false) > 0 and host.scene_sequence(8, 3, true) > 0)
  assert(host.empty_storage())

  result = host.open("selected-campaign-opening")
  assert(result == "", result)
  assert(host.empty_storage())

  local deadline = ((2010 - 1970) * 12 * 30 + 2 * 30 + 25) * 86400 + 7 * 3600
  local runnable = host.scene_sequence(7, 4, false)
  local deferred = host.scene_sequence(8, 3, true)
  local function check_campaign()
    assert(host.campaign_program_version("survey") == 2.5)
    assert(host.campaign_program_version("revelation") == -1)
    assert(host.scene_deadline(7, 4, false) == deadline and host.scene_deadline(8, 3, true) == deadline + 60)
    assert(host.scene_sequence(7, 4, false) == runnable and host.scene_sequence(8, 3, true) == deferred)
    assert(host.scene_sequence(1, 2, false) == 0 and host.scene_sequence(1, 2, true) == 0)
  end
  assert(deferred > 0 and runnable == deferred + 1)
  check_campaign()

  host.publish()
  assert(not host.empty_storage())
  host.reopen("")
  check_campaign()
  host.reopen("selected-campaign-failure")
  check_campaign()
  host.reopen("legacy-foreign-campaign-opening")
  check_campaign()
  return nil
end

return {run = run}
