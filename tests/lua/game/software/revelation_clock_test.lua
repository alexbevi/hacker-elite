-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:tasks.revelation-clock"
  host.test("launch_and_whole_seconds", target, "")
  host.test("first_tick_fallback", target, "")
  host.test("wraparound", target, "")
  return nil
end

local function launch_and_whole_seconds()
  host.initialize(1999)
  assert(host.sample(2000) == 1)
  assert(host.sample(2999) == -1)
  assert(host.sample(11999) == 10)
  assert(host.sample(12000) == 11)
  return nil
end

local function first_tick_fallback()
  host.initialize(-1)
  assert(host.sample(999) == 0)
  assert(host.sample(999) == -1)
  assert(host.sample(1000) == 1)
  return nil
end

local function wraparound()
  host.initialize(0xfffffff0)
  assert(host.sample(0xfffffff0) == 0)
  assert(host.sample(0) == -1)
  assert(host.sample(703) == -1)
  assert(host.sample(704) == 1)
  return nil
end

return {
  cases = cases,
  launch_and_whole_seconds = launch_and_whole_seconds,
  first_tick_fallback = first_tick_fallback,
  wraparound = wraparound,
}
