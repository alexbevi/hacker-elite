-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("arrest_warning", "hacker-elite:events.arrest-warning", "")
  host.test("arrest", "hacker-elite:events.arrest", "")
  host.test("federal_warning", "hacker-elite:events.shot-by-feds-warning", "")
  host.test("federal_outcome", "hacker-elite:events.shot-by-feds", "")
  return nil
end

local function dispatch()
  host.expect_string("select_person_legal", "world.person-legal")
  host.dispatch("v1", 10, 11)
  assert(host.accepts("v1") and not host.accepts("v2"))
  return nil
end

return {
  cases = cases,
  arrest_warning = dispatch,
  arrest = dispatch,
  federal_warning = dispatch,
  federal_outcome = dispatch,
}
