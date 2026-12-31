-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("legacy_records_first_qualifying_visit", "hacker-elite:world.legacy-plot-site-visit", "")
  return nil
end

local function legacy_records_first_qualifying_visit()
  host.fresh_invocations()
  host.expect_count("visit_marker", 0)
  host.expect_boolean_result("legacy_company_matches", false)
  host.run()

  host.expect_count("visit_marker", 0)
  host.expect_boolean_result("legacy_company_matches", true)
  host.expect_integer("set_visit_marker", 1)
  host.run()

  host.expect_count("visit_marker", 1)
  host.run()

  return nil
end

return {
  cases = cases,
  legacy_records_first_qualifying_visit = legacy_records_first_qualifying_visit,
}
