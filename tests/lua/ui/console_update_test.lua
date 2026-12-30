-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:console-update"
  host.test("frame_order", target, "")
  host.test("clock_boundaries", target, "")
  return nil
end

local function frame_order()
  assert(host.console_update(100, true, 99, 0) == "reveal")
  assert(host.console_update(100, false, -1, -1) == "wait")
  assert(host.console_update(100, false, -1, 200) == "schedule")
  assert(host.console_update(100, false, -1, 0) == "dispatch")
  return nil
end

local function clock_boundaries()
  assert(host.console_update(99, false, 100, 0) == "wait-until-deadline")
  assert(host.console_update(100, false, 100, 0) == "wait-until-deadline")
  assert(host.console_update(101, false, 100, 0) == "dispatch")
  assert(host.console_update(0xfffffffe, false, 0xffffffff, 0) == "wait-until-deadline")
  assert(host.console_update(0, false, 0xffffffff, 0) == "dispatch")
  assert(host.console_update(0xffffffff, false, 0, 0) == "wait-until-deadline")
  assert(host.console_update(0x80000000, false, 0, 0) == "wait-until-deadline")
  return nil
end

return { cases = cases, frame_order = frame_order, clock_boundaries = clock_boundaries }
