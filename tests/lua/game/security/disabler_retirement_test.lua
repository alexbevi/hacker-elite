-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("first_eligible_second", "hacker-elite:tasks.security-disable-retirement", "")
  return nil
end

local function first_eligible_second()
  for _, kind in ipairs({"proxy", "firewall"}) do
    assert(host.retire_at(kind, "failed", 0) == 3)
    assert(host.retire_at(kind, "succeeded", 4294967) == 4294970)
  end
  return nil
end

return { cases = cases, first_eligible_second = first_eligible_second }
