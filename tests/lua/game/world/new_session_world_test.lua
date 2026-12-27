-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("full_opening", "hacker-elite:session.new-world", "")
  host.test("date_only_opening_with_resources", "hacker-elite:session.new-world", "")
  host.test("opening_without_world_resources", "hacker-elite:session.new-world", "")
  return nil
end

local function expect_through_company_officials()
  host.expect_call("prepare_actors")
  host.expect_call("prepare_security_and_mail")
  host.expect_call("prepare_missions")
  host.expect_call("assign_company_officials")
end

local function full_opening()
  expect_through_company_officials()
  host.expect_call("prepare_late_world")
  host.expect_call("prepare_contacts")
  host.expect_call("prepare_schedule")
  host.expect_call("finalize_opening")
  host.expect_call("prepare_mission_contributions")
  host.prepare(true, true, true)
  return nil
end

local function date_only_opening_with_resources()
  expect_through_company_officials()
  host.expect_call("prepare_late_world")
  host.expect_call("prepare_contacts")
  host.expect_call("prepare_schedule")
  host.prepare(true, false, false)
  return nil
end

local function opening_without_world_resources()
  expect_through_company_officials()
  host.expect_call("prepare_contacts")
  host.expect_call("prepare_schedule")
  host.prepare(false, false, false)
  return nil
end

return {
  cases = cases,
  full_opening = full_opening,
  date_only_opening_with_resources = date_only_opening_with_resources,
  opening_without_world_resources = opening_without_world_resources,
}
