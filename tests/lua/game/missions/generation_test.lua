-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("no_eligible_employer", "hacker-elite:missions.generate", "")
  return nil
end

local function no_eligible_employer()
  host.expect_count("company_index_count", 2)
  host.stub_index_string("company_name", 1, "Uplink")
  host.stub_index_string("company_name", 2, "Dormant Company")
  host.expect_draw("company_type", 2, 0)
  host.generate(4000000, 1, "")
  return nil
end

return { cases = cases, no_eligible_employer = no_eligible_employer }
