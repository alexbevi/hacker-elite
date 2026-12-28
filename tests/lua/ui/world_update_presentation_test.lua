-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prepare", "hacker-elite:world-update-presentation", "")
  return nil
end

local function prepare()
  host.expect_call("prepare_refresh")
  host.expect_call("prepare_cues")
  assert(host.world_update_presentation(true, true, true, false) == "memory-and-remote")

  host.expect_call("prepare_cues")
  assert(host.world_update_presentation(false, true, false, true) == "disconnect")
  assert(host.world_update_presentation(false, false, false, false) == "remote")
  return nil
end

return {cases = cases, prepare = prepare}
