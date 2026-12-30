-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("intervals", "hacker-elite:frontend-wake", "")
  host.test("poll_interval", "hacker-elite:frontend-worker-wake", "")
  host.test("save_interval", "hacker-elite:frontend-save-wake", "")
  host.test("caret_interval", "hacker-elite:frontend-caret", "")
  host.test("caret_phase", "hacker-elite:frontend-caret-phase", "")
  return nil
end

local function intervals()
  local wake = host.frontend_wake
  assert(wake(0, false, false, false, false, false, false, 0, "login", "login", 0, 0) == -1)
  assert(wake(0, true, false, false, false, false, false, 0, "login", "login", 0, 0) == 16)
  assert(wake(0, false, true, false, false, false, false, 0, "login", "login", 0, 0) == 16)
  assert(wake(0, false, false, true, false, false, false, 16, "login", "login", 0, 0) == 16)
  assert(wake(0, false, false, false, true, false, false, 0, "login", "login", 0, 0) == -1)
  assert(wake(0, false, false, false, false, false, true, 0, "login", "login", 0, 0) == -1)
  assert(wake(12000, false, false, false, false, true, false, 0, "desktop", "", 0, 0) == 1000)
  assert(wake(12999, false, false, false, false, true, false, 0, "desktop", "", 0, 0) == 1)
  assert(wake(12999, true, false, false, false, true, false, 0, "desktop", "", 0, 0) == 1)
  assert(wake(0, false, false, false, false, false, false, 7, "login", "login", 0, 0) == 7)
  assert(wake(0, true, false, false, false, false, false, 24, "login", "login", 0, 0) == 16)
  assert(wake(12999, false, false, true, false, true, false, 16, "desktop", "", 0, 0) == 1)
  assert(wake(0, false, false, false, false, false, false, 0, "desktop", "", 120, 0) == 120)
  assert(wake(0, true, false, false, false, false, false, 0, "desktop", "", 7, 0) == 7)
  assert(wake(0, false, false, false, false, false, false, 16, "desktop", "", 120, 0) == 16)
  assert(wake(0, false, false, false, false, false, false, 0, "login", "login", 0, 250) == 250)
  assert(wake(0, true, false, false, false, false, false, 0, "login", "login", 0, 3) == 3)
  assert(wake(0, false, false, true, false, false, false, 16, "login", "login", 0, 250) == 16)
  assert(wake(0, false, false, false, false, false, false, 0, "desktop", "", 10, 250) == 10)
  assert(wake(12999, false, false, false, false, true, false, 0, "desktop", "", 0, 250) == 1)
  return nil
end

local function poll_interval()
  assert(host.frontend_poll_wake() == 16)
  return nil
end

local function caret_interval()
  assert(host.caret_interval(true) == 1000)
  assert(host.caret_interval(false) == 1000)
  return nil
end

local function caret_phase()
  local sample = host.caret_sample
  assert(sample(0, 1000, 1000) == 1000)
  assert(sample(999, 1000, 1000) == 1)
  assert(sample(1000, 1000, 1000) == -1000)
  assert(sample(1999, 1000, 1000) == -1)
  assert(sample(2000, 1000, 1000) == 1000)
  assert(sample(250, 250, 400) == -400)
  assert(sample(4294967296 + 1704, 1000, 1000) == -1000)
  return nil
end

return {
  cases = cases, intervals = intervals, poll_interval = poll_interval,
  save_interval = poll_interval, caret_interval = caret_interval, caret_phase = caret_phase
}
