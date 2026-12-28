-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.schedule"
  host.test("opening", target, "")
  host.test("partial", target, "")
  host.test("restored", target, "")
  host.test("disabled_fine_phase", target, "")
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
  local cadence = stateless_cadences[kind]
  if kind == "mission-due-check" then
    host.expect_string_flag_integer("event_initial_date", "missions.fine-expiry", initial, deadline)
    host.expect_string_string_integer("seed_event", kind, "", deadline)
  elseif cadence then
    host.expect_string_flag_integer("event_deadline", cadence, initial, deadline)
    if kind == "membership-fee" or kind == "recent-hack-check" then host.stub_count("date", 1201) end
    host.expect_string_string_integer("seed_event", kind, "", deadline)
  else
    host.expect_string_flag_integer("deadline", kind, initial, deadline)
    host.expect_string_integer("register", kind, deadline)
  end
end

local function opening()
  set_missing(true)
  host.stub_flag("fact", "new-world", true)
  host.stub_flag("fact", "growth-seed-allowed", true)
  host.stub_flag("fact", "company-world", true)
  host.stub_flag("fact", "npc-world", true)
  host.stub_flag("fact", "membership-data", true)
  host.stub_flag("fact", "fine-phase-unknown", true)
  for index, kind in ipairs(opening_order) do
    expect_event(kind, true, 1200 + index)
  end
  host.prepare()
  return nil
end

local function partial()
  set_missing(true)
  host.stub_flag("missing", "loan-interest", false)
  host.stub_flag("fact", "new-world", false)
  host.stub_flag("fact", "growth-seed-allowed", false)
  host.stub_flag("fact", "company-world", false)
  host.stub_flag("fact", "npc-world", false)
  host.stub_flag("fact", "membership-data", true)
  host.stub_flag("fact", "fine-phase-unknown", false)
  expect_event("security-reset", false, 2000)
  expect_event("membership-fee", true, 4000)
  expect_event("offer-expiry", false, 3000)
  host.prepare()
  return nil
end

local function restored()
  set_missing(false)
  host.stub_flag("fact", "new-world", false)
  host.prepare()
  return nil
end

local function disabled_fine_phase()
  set_missing(false)
  host.stub_flag("missing", "mission-due-check", true)
  host.stub_flag("fact", "new-world", false)
  host.stub_flag("fact", "fine-phase-unknown", true)
  expect_event("mission-due-check", false, 0)
  host.prepare()
  return nil
end

return {
  cases = cases,
  opening = opening,
  partial = partial,
  restored = restored,
  disabled_fine_phase = disabled_fine_phase,
}
