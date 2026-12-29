-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("timing", "hacker-elite:map-route-animation", "")
  return nil
end

local function timing()
  local advance = host.map_route_animation
  assert(advance(2, 100, 100, true, 8) == -1)
  assert(advance(2, 101, 100, true, 8) == 3)
  assert(advance(3, 200, 200, true, 8) == -1)
  assert(advance(3, 201, 200, true, 8) == 4)
  assert(advance(7, 2000, 200, false, 8) == -1)
  assert(advance(7, 2000, 200, true, 8) == 0)
  return nil
end

return { cases = cases, timing = timing }
