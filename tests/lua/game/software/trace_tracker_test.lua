-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  for _, name in ipairs({"clock_order", "mute_and_reopen", "caption_modes", "overdue", "idle"}) do
    host.test(name, "hacker-elite:software.trace-tracker", "")
  end
  return nil
end

local function clock(...)
  for _, time in ipairs({...}) do
    host.expect_count("clock", time)
  end
end

local function caption(phase, value, estimate, refreshed)
  host.expect_string_three_integers("caption", phase, value, estimate, refreshed)
end

local function clock_order()
  clock(1000)
  host.expect_integers("prediction", 1, 61000)
  clock(1001, 1002, 1003)
  host.expect_integers("schedule", 4002, 2999)
  clock(1004, 1005, 1006)
  caption("estimate", 60, 59, 1006)
  assert(host.observe(4, true, 1, 4, 60, true, -1, -1, -1, 0))
  return nil
end

local function mute_and_reopen()
  clock(1000, 1000, 1000)
  host.expect_integers("schedule", 4000, 3000)
  clock(1000, 1000, 1000)
  caption("estimate", 60, 60, 1000)
  assert(host.observe(4, true, 1, 4, 60, true, 1, 61000, -1, 0))
  clock(3999, 3999)
  assert(not host.observe(4, true, 1, 4, 999, true, 1, 61000, 4000, 3700))
  clock(4000, 4000, 4000)
  host.expect_integers("schedule", 6850, 2850)
  clock(4000)
  assert(not host.observe(4, true, 1, 4, 999, false, 1, 61000, 4000, 3700))
  clock(4200, 4200, 4200, 4200)
  caption("estimate", 999, 56, 4200)
  assert(not host.observe(4, true, 1, 4, 999, true, 1, 61000, 6850, 3700))
  clock(6850, 6850, 6850)
  host.expect_integers("schedule", 9557, 2707)
  clock(6850, 6850, 6850)
  caption("estimate", 999, 54, 6850)
  assert(host.observe(4, true, 1, 4, 999, true, 1, 61000, 6850, 4200))
  return nil
end

local function caption_modes()
  clock(1501)
  host.expect_integers("prediction", 3, 61501)
  clock(1501)
  caption("traced", 0, 0, -1)
  assert(not host.observe(2, true, 3, 4, 60, true, 1, 61000, 4000, 1500))
  for _, mode in ipairs({
    {1, 1, "progress", 0, 0}, {1, 2, "imminent", 0, 0}, {2, 1, "percentage", 33, 0},
    {3, 1, "seconds", 60, 0}, {4, 1, "estimate", 60, 59},
  }) do
    local version, cursor, phase, value, estimate = table.unpack(mode)
    clock(1500, 1500)
    if version == 4 then clock(1500) end
    clock(1500)
    caption(phase, value, estimate, 1500)
    assert(not host.observe(version, true, cursor, 4, 60, true, cursor, 61000, 4000, 1000))
  end
  return nil
end

local function overdue()
  clock(4000, 4001, 4002)
  host.expect_integers("schedule", 3902, -100)
  clock(4003, 4004, 4005)
  caption("estimate", 1, 0, 4005)
  assert(host.observe(4, true, 1, 4, 1, true, 1, 2000, 3000, 1000))
  return nil
end

local function idle()
  caption("none", 0, 0, -1)
  assert(not host.observe(4, false, 0, 0, 0, true, 1, 61000, 4000, 0))
  return nil
end

return {cases = cases, clock_order = clock_order, mute_and_reopen = mute_and_reopen,
  caption_modes = caption_modes, overdue = overdue, idle = idle}
