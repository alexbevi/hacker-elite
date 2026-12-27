-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("intervals", "hacker-elite:frontend-wake", "")
  return nil
end

local function intervals()
  local wake = host.frontend_wake
  assert(wake(0, false, false, false, false, false, false) == -1)
  assert(wake(0, true, false, false, false, false, false) == 16)
  assert(wake(0, false, true, false, false, false, false) == 16)
  assert(wake(0, false, false, true, false, false, false) == 16)
  assert(wake(0, false, false, false, true, false, false) == 16)
  assert(wake(0, false, false, false, false, false, true) == 16)
  assert(wake(12000, false, false, false, false, true, false) == 1000)
  assert(wake(12999, false, false, false, false, true, false) == 1)
  assert(wake(12999, true, false, false, false, true, false) == 16)
  return nil
end

return {cases = cases, intervals = intervals}
