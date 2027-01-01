-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.opening-event-admission"
  host.test("prepared_interest", target, "")
  host.test("membership_facts", target, "")
  host.test("owner_qualification", target, "")
  return nil
end

local function prepared_interest()
  host.stub_count("prepared_interest_deadline", 80)
  host.run("hacker-elite", "loan-interest", "", 80, 100)
  return nil
end

local function membership_facts()
  host.expect_call("require_membership_data")
  host.run("hacker-elite", "membership-fee", "", 100, 100)
  return nil
end

local function owner_qualification()
  host.run("another-pack", "loan-interest", "payload", 100, 100)
  return nil
end

return {cases = cases, prepared_interest = prepared_interest, membership_facts = membership_facts,
        owner_qualification = owner_qualification}
