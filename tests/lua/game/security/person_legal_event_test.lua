-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("arrest_warning", "hacker-elite:events.arrest-warning", "")
  host.test("arrest", "hacker-elite:events.arrest", "")
  host.test("federal_warning", "hacker-elite:events.shot-by-feds-warning", "")
  host.test("federal_outcome", "hacker-elite:events.shot-by-feds", "")
  return nil
end

local function apply_once()
  host.expect_call("apply")
  host.dispatch("v1", 10, 11)
  return nil
end

return {
  cases = cases,
  arrest_warning = apply_once,
  arrest = apply_once,
  federal_warning = apply_once,
  federal_outcome = apply_once,
}
