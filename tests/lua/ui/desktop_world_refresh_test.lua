-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("prepare", "hacker-elite:desktop-world-refresh", "")
  return nil
end

local function refresh(notifications, pane, account, financial, uplink, neuromancer)
  return host.world_refresh(notifications, false, false, false, false, false, false,
                            pane, account, financial, uplink, neuromancer)
end

local function prepare()
  host.expect_call("prepare_notifications")
  host.expect_call("prepare_finance")
  assert(refresh(true, "finance", true, true, true, true) == "prepared")

  host.expect_call("prepare_finance")
  assert(refresh(false, "finance", true, false, false, false) == "prepared")
  host.expect_call("prepare_finance")
  assert(refresh(false, "finance", false, true, false, false) == "prepared")

  host.expect_call("prepare_status")
  assert(refresh(false, "status", true, true, true, false) == "prepared")
  host.expect_call("prepare_status")
  assert(refresh(false, "status", false, false, false, true) == "prepared")

  assert(refresh(false, "", true, true, true, true) == "prepared")
  assert(refresh(false, "finance", false, false, true, true) == "prepared")
  assert(refresh(false, "status", true, true, false, false) == "prepared")
  return nil
end

return {cases = cases, prepare = prepare}
