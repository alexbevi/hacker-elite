-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("eligibility", "hacker-elite:missions.generation-opening", "")
  return nil
end

local function eligibility()
  assert(host.seed_allowed(true, true, 0))
  assert(host.seed_allowed(true, true, 3))
  assert(not host.seed_allowed(false, true, 0))
  assert(not host.seed_allowed(true, false, 0))
  return nil
end

return { cases = cases, eligibility = eligibility }
