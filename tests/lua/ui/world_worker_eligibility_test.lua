-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("eligibility", "hacker-elite:world-worker-eligibility", "")
  return nil
end

local function eligibility()
  local eligible = host.world_worker_eligible
  assert(not eligible(3, false, false, false))
  assert(not eligible(3, false, false, true))
  assert(eligible(3, true, false, false))
  assert(eligible(3, false, true, false))
  for _, speed in ipairs({0, 1, 2, 4}) do
    assert(not eligible(speed, true, true, true))
  end
  return nil
end

return { cases = cases, eligibility = eligibility }
