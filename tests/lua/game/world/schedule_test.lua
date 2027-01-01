-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.schedule"
  host.test("opening", target, "")
  host.test("partial", target, "")
  host.test("missing_fee_facts", target, "")
  host.test("restored", target, "")
  host.test("disabled_fine_phase", target, "")
  host.test("retained_fine_phase", target, "")
  host.test("legacy_completion", "hacker-elite:world.legacy-opening-completion", "")
  host.test("legacy_deadlines", "hacker-elite:world.legacy-opening-deadline", "")
  host.test("legacy_requests", "hacker-elite:world.legacy-opening-requests", "")
  host.test("queue_application", "hacker-elite:world.opening-queue-application", "")
  host.test("capabilities", "hacker-elite:world.opening-capabilities", "")
  return nil
end

local opening_order = {
  "company-growth", "mission-generation", "security-reset",
  "mission-due-check", "recent-hack-check", "npc-dispatch",
  "membership-fee", "offer-expiry", "loan-interest"
}

local function set_missing(missing)
  for _, kind in ipairs(opening_order) do
    host.stub_flag("missing", kind, missing)
  end
end

local stateless_cadences = {
  ["company-growth"] = "world.company-growth",
  ["mission-generation"] = "missions.generate",
  ["security-reset"] = "world.security-reset",
  ["recent-hack-check"] = "world.recent-hacks",
  ["npc-dispatch"] = "missions.npc-dispatch",
  ["membership-fee"] = "world.membership-fee",
  ["offer-expiry"] = "missions.expire",
}

local function expect_event(kind, initial, deadline)
  if kind == "mission-generation" then
    host.expect_string_flag_result("mission_generation_seed_allowed", "missions.generation-opening", true)
  elseif kind == "recent-hack-check" then
    host.expect_string_flag_result("recent_hack_seed_allowed", "world.recent-hacks-opening", true)
  elseif kind == "npc-dispatch" then
    host.expect_string_flag_result("npc_dispatch_seed_allowed", "missions.npc-dispatch-opening", true)
  elseif kind == "membership-fee" then
    host.expect_string_flag_result("membership_fee_seed_allowed", "world.membership-fee-opening", true)
  end
  local cadence = stateless_cadences[kind]
  if kind == "mission-due-check" then
    host.expect_text_result("mission_due_phase", "unknown")
    host.expect_string_flag_integer("event_initial_date", "missions.fine-expiry", initial, deadline)
    host.expect_flag_integer("initialize_mission_due_phase", deadline ~= 0, deadline)
    return
  end
  if kind == "loan-interest" then
    host.expect_count("interest_deadline", deadline)
  else
    host.expect_string_flag_integer("event_deadline", cadence, initial, deadline)
    if kind == "membership-fee" or kind == "recent-hack-check" then host.stub_count("date", 1201) end
  end
  host.expect_string_string_integer("seed_event", kind, "", deadline)
end

local function expect_completion()
  host.expect_call("apply_recurring_events")
  host.expect_call("admit_campaign_scenes")
  host.expect_call("prepare_pack_simulations")
end

local function run_schedule()
  expect_completion()
  host.prepare()
end

local function legacy_completion()
  expect_completion()
  host.run()
  return nil
end

local function legacy_deadlines()
  host.fresh_invocations()
  for index, kind in ipairs(opening_order) do
    local deadline = 1200 + index
    if kind == "loan-interest" then
      host.expect_count("interest_deadline", deadline)
    elseif kind == "mission-due-check" then
      deadline = 0
      host.expect_string_flag_integer("event_initial_date", "missions.fine-expiry", false, deadline)
    else
      local calendar_start = kind == "membership-fee" or kind == "recent-hack-check"
      host.expect_string_flag_integer("event_deadline", stateless_cadences[kind], calendar_start, deadline)
      if calendar_start then host.stub_count("date", 1200) end
    end
    assert(host.deadline(kind, false) == deadline)
  end
  return nil
end

local function legacy_requests()
  host.expect_integer("resolve_deadline", 1)
  host.expect_integer("apply_request", 1)
  host.expect_integer("resolve_deadline", 2)
  host.expect_integer("apply_request", 2)
  host.run(2)
  return nil
end

local function queue_application()
  host.fresh_invocations()
  host.expect_integer("apply_request", 1)
  host.expect_integer("apply_request", 2)
  host.run(2, false)

  host.expect_call("apply_legacy_requests")
  host.run(2, true)
  return nil
end

local function capabilities()
  local function check(stateless, seeds, dated, expected)
    for version = 1, 11 do
      host.stub_flag("has_feature", "world-schedule-stateless-v" .. version, version == stateless)
    end
    for version = 1, 5 do
      host.stub_flag("has_feature", "world-schedule-seed-selection-v" .. version, version == seeds)
    end
    host.stub_flag("has_feature", "world-schedule-facts-v1", dated)
    host.stub_flag("has_feature", "world-schedule-deadlines-v1", dated)
    for _, capability in ipairs(expected) do host.expect_string("enable", capability) end
    host.run()
  end
  host.fresh_invocations()
  check(0, 0, false, {})
  check(6, 2, true, {"facts", "dated-registration", "stateless-events", "initial-date",
    "growth-seed", "membership-fee-seed"})
  check(9, 0, false, {"facts", "dated-registration", "stateless-events", "initial-date",
    "calendar", "prepared-interest", "named-registration"})
  check(11, 5, false, {"facts", "dated-registration", "stateless-events", "initial-date",
    "calendar", "prepared-interest", "named-registration", "fine-phase", "completion",
    "growth-seed", "membership-fee-seed", "recent-hacks-seed", "mission-seed", "npc-seed"})
  return nil
end

local function opening()
  set_missing(true)
  host.stub_flag("fact", "new-world", true)
  host.expect_string_flag_result("company_growth_seed_allowed", "world.company-growth", true)
  for index, kind in ipairs(opening_order) do
    expect_event(kind, true, 1200 + index)
  end
  run_schedule()
  return nil
end

local function partial()
  set_missing(true)
  host.stub_flag("missing", "loan-interest", false)
  host.stub_flag("fact", "new-world", false)
  host.expect_string_flag_result("company_growth_seed_allowed", "world.company-growth", false)
  host.expect_string_flag_result("mission_generation_seed_allowed", "missions.generation-opening", false)
  host.stub_text("mission_due_phase", "disabled")
  expect_event("security-reset", false, 2000)
  host.expect_string_flag_result("recent_hack_seed_allowed", "world.recent-hacks-opening", false)
  host.expect_string_flag_result("npc_dispatch_seed_allowed", "missions.npc-dispatch-opening", false)
  expect_event("membership-fee", true, 4000)
  expect_event("offer-expiry", false, 3000)
  run_schedule()
  return nil
end

local function missing_fee_facts()
  set_missing(false)
  host.stub_flag("missing", "membership-fee", true)
  host.stub_flag("fact", "new-world", false)
  host.expect_string_flag_result("membership_fee_seed_allowed", "world.membership-fee-opening", false)
  run_schedule()
  return nil
end

local function restored()
  set_missing(false)
  host.stub_flag("fact", "new-world", false)
  run_schedule()
  return nil
end

local function disabled_fine_phase()
  set_missing(false)
  host.stub_flag("missing", "mission-due-check", true)
  host.stub_flag("fact", "new-world", false)
  expect_event("mission-due-check", false, 0)
  run_schedule()
  return nil
end

local function retained_fine_phase()
  set_missing(false)
  host.stub_flag("missing", "mission-due-check", true)
  host.stub_flag("fact", "new-world", false)
  host.expect_text_result("mission_due_phase", "disabled")
  run_schedule()
  return nil
end

return {
  cases = cases,
  opening = opening,
  partial = partial,
  restored = restored,
  missing_fee_facts = missing_fee_facts,
  disabled_fine_phase = disabled_fine_phase,
  retained_fine_phase = retained_fine_phase,
  legacy_completion = legacy_completion,
  legacy_deadlines = legacy_deadlines,
  legacy_requests = legacy_requests,
  queue_application = queue_application,
  capabilities = capabilities,
}
