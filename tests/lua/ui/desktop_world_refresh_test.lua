-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prepare", "hacker-elite:desktop-world-refresh", "")
  return nil
end

local function prepare()
  host.expect_call("prepare_notifications")
  host.expect_call("prepare_finance")
  assert(host.world_refresh(true, true, false, true, true, false, false) == "prepared")

  host.expect_call("prepare_finance")
  assert(host.world_refresh(false, true, false, true, false, false, false) == "prepared")
  host.expect_call("prepare_finance")
  assert(host.world_refresh(false, true, false, false, true, false, false) == "prepared")
  host.expect_call("prepare_status")
  assert(host.world_refresh(false, false, true, false, false, true, false) == "prepared")
  host.expect_call("prepare_status")
  assert(host.world_refresh(false, false, true, false, false, false, true) == "prepared")
  assert(host.world_refresh(false, false, false, false, false, false, false) == "prepared")
  return nil
end

return {cases = cases, prepare = prepare}
