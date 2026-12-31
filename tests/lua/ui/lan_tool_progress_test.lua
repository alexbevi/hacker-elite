-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("scan", "hacker-elite:lan-tool-progress", "")
  host.test("probe", "hacker-elite:lan-tool-progress", "")
  host.test("placement", "hacker-elite:lan-tool-progress", "")
  return nil
end

local function scan()
  local step = host.step_lan_progress
  host.expect_integer("set_width", 30)
  host.expect_string_integer("play", "done.wav", 100)
  assert(step("LAN_Scan", "scanning", "scanning", "scanning", 300, 75, false, true) == "")
  host.expect_integer("set_width", 0)
  assert(step("LAN_Scan", "scanning", "finished", "finished", 0, 0, false, false) == "finished")
  return nil
end

local function probe()
  local step = host.step_lan_progress
  host.expect_integer("set_width", 8)
  assert(step("LAN_Probe", "scanning", "links", "scanning", 70, 10, false, false) == "links")
  host.expect_integer("set_width", 66)
  host.expect_string_integer("play", "done.wav", 100)
  assert(step("LAN_Probe", "links", "links", "links", 100, 10, false, true) == "")
  host.expect_integer("set_width", 120)
  assert(step("LAN_Probe", "links", "finished", "finished", 100, 100, false, false) == "finished")
  return nil
end

local function placement()
  local step = host.step_lan_progress
  host.expect_integer("set_width", 0)
  host.expect_string_integer("move_with", "absolute", 300)
  assert(step("LAN_Probe", "idle", "targeted", "targeted", 70, 0, true, false) == "")
  host.expect_string_integer("move_with", "absolute", 300)
  assert(step("LAN_Probe", "finished", "finished", "finished", 70, 0, true, false) == "")
  host.expect_string_integer("move_with", "absolute", 300)
  assert(step("LAN_Spoof", "failed", "failed", "failed", 100, 0, true, false) == "")
  return nil
end

return { cases = cases, scan = scan, probe = probe, placement = placement }
