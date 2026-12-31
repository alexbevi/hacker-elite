-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("advances", "hacker-elite:world.mission-progress", "")
  host.test("wraps_signed_range", "hacker-elite:world.mission-progress", "")
  return nil
end

local function advances()
  assert(host.advance("systems-destroyed", 0) == 1)
  assert(host.advance("lives-ruined", 17) == 18)
  return nil
end

local function wraps_signed_range()
  assert(host.advance("systems-destroyed", 2147483647) == -2147483648)
  assert(host.advance("lives-ruined", -1) == 0)
  return nil
end

return {cases = cases, advances = advances, wraps_signed_range = wraps_signed_range}
