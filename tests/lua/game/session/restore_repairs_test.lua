-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:session.restore-repairs"
  host.test("legacy_mounted", target, "")
  host.test("known_mounted", target, "")
  host.test("legacy_unmounted", target, "")
  return nil
end

local function check_repairs(mounted, registered, known)
  local function expect_repair(name)
    host.stub_flag("has_saved_fact", name, known)
    if not known then host.expect_call("repair_" .. name) end
  end

  expect_repair("remote_files")
  if mounted then
    for _, fact in ipairs({
      "companies", "population", "social_security", "initialized_computers", "criminal_records", "financial_records",
    }) do
      expect_repair(fact)
    end
    host.expect_call("prepare_password_challenges")
  end
  host.expect_call("recover_service_roles")
  if registered then host.expect_call("prepare_player_accounts") end
  host.expect_call("prepare_administration")
  return host.prepare(mounted, registered)
end

return {
  cases = cases,
  legacy_mounted = function() return check_repairs(true, false, false) end,
  known_mounted = function() return check_repairs(true, true, true) end,
  legacy_unmounted = function() return check_repairs(false, true, false) end,
}
