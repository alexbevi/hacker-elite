-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("full_opening", "hacker-elite:session.new-world", "")
  host.test("date_only_opening_with_resources", "hacker-elite:session.new-world", "")
  host.test("opening_without_world_resources", "hacker-elite:session.new-world", "")
  host.test("mounted_new_data", "hacker-elite:session.new-world-data", "")
  host.test("mounted_known_data", "hacker-elite:session.new-world-data", "")
  host.test("unmounted_new_data", "hacker-elite:session.new-world-data", "")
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

local function check_new_data(needs_records, needs_challenges, needs_accounts)
  local function expect(step, needed)
    host.stub_flag("needs_step", step, needed)
    if needed then host.expect_call(step) end
  end

  expect("prepare_social_security", needs_records)
  expect("prepare_initialized_computers", needs_records)
  expect("prepare_criminal_records", needs_records)
  expect("prepare_financial_records", needs_records)
  expect("prepare_password_challenges", needs_challenges)
  expect("prepare_player_accounts", needs_accounts)
  expect("prepare_administration", true)
  return host.prepare()
end

return {
  cases = cases,
  full_opening = full_opening,
  date_only_opening_with_resources = date_only_opening_with_resources,
  opening_without_world_resources = opening_without_world_resources,
  mounted_new_data = function() return check_new_data(true, true, true) end,
  mounted_known_data = function() return check_new_data(false, true, false) end,
  unmounted_new_data = function() return check_new_data(false, false, true) end,
}
