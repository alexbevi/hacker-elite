-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("legacy_records_first_qualifying_visit", "hacker-elite:world.legacy-plot-site-visit", "")
  host.test("saved_marker_is_a_visit_when_nonzero", "hacker-elite:world.plot-site-visit-fact", "")
  host.test("replacement_owns_marker_interpretation", "hacker-elite:world.plot-site-visit-fact", "plot-site-visit-fact")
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

local function saved_marker_is_a_visit_when_nonzero()
  assert(host.visited(0) == false)
  assert(host.visited(1) == true)
  assert(host.visited(-1) == true)
  return nil
end

local function replacement_owns_marker_interpretation()
  assert(host.visited(1) == false)
  assert(host.visited(7) == true)
  return nil
end

return {
  cases = cases,
  replacement_owns_marker_interpretation = replacement_owns_marker_interpretation,
  saved_marker_is_a_visit_when_nonzero = saved_marker_is_a_visit_when_nonzero,
  legacy_records_first_qualifying_visit = legacy_records_first_qualifying_visit,
}
