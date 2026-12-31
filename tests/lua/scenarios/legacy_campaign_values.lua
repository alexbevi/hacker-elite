-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local failure = host.open("duplicate-campaign-defaults")
  assert(host.contains(failure, "Invalid or repeated legacy plot opening values"), failure)
  assert(host.empty_storage())
  failure = host.open("duplicate-legacy-scene")
  assert(host.contains(failure, "Plot opening failed"), failure)
  assert(host.empty_storage())

  local result = host.open("legacy-campaign-defaults")
  assert(result == "", result)
  assert(host.campaign_program_version("faith") == 0)
  assert(host.campaign_program_version("revelation") == 0.25)
  assert(host.campaign_faction() == 0)
  local date = host.scene_deadline(1, 2, false)
  local sequence = host.scene_sequence(1, 2, false)
  assert(date ~= 0 and sequence ~= 0)
  local seed = host.random_seed()

  local function check_replacement()
    assert(host.campaign_program_version("faith") == 0.5)
    assert(host.campaign_program_version("revelation") == 0.25)
    assert(host.campaign_faction() == -1)
    assert(host.scene_deadline(1, 2, false) == 0)
    assert(host.scene_deadline(1, 3, false) == date)
    assert(host.scene_sequence(1, 3, false) == sequence)
  end

  result = host.open("custom-campaign-defaults")
  assert(result == "", result)
  check_replacement()
  assert(host.random_seed() == seed)

  host.publish()
  host.reopen("duplicate-campaign-defaults")
  check_replacement()
  return nil
end

return {run = run}
