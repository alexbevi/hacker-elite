-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prepare", "hacker-elite:world-update-presentation", "")
  return nil
end

local function prepare()
  host.expect_call("prepare_refresh")
  host.expect_call("prepare_cues")
  assert(host.world_update_presentation(true, true, false, false, true, true) == "memory-and-remote")

  host.expect_call("prepare_refresh")
  assert(host.world_update_presentation(true, false, true, false, true, false) == "remote")
  host.expect_call("prepare_refresh")
  assert(host.world_update_presentation(true, false, false, false, false, true) == "remote")

  host.expect_call("prepare_cues")
  assert(host.world_update_presentation(false, true, false, true, true, true) == "disconnect")
  assert(host.world_update_presentation(false, false, false, false, true, true) == "remote")
  return nil
end

return {cases = cases, prepare = prepare}
