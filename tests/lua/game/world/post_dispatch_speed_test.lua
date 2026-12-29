-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("clock_policy", "hacker-elite:world.post-dispatch-speed", "")
  return nil
end

local function clock_policy()
  for speed = 0, 4 do
    assert(host.select_speed(speed, false) == speed)
    assert(host.select_speed(speed, true) == 0)
  end
  return nil
end

return { cases = cases, clock_policy = clock_policy }
