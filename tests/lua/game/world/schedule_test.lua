-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.schedule"
  host.test("opening", target, "")
  host.test("partial", target, "")
  host.test("restored", target, "")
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

local function opening()
  set_missing(true)
  host.stub_flag("fact", "growth-seed-allowed", true)
  host.stub_flag("fact", "company-world", true)
  host.stub_flag("fact", "npc-world", true)
  host.stub_flag("fact", "membership-data", true)
  host.stub_flag("fact", "fine-phase-unknown", true)
  for _, kind in ipairs(opening_order) do
    host.expect_string("register", kind)
  end
  host.prepare()
  return nil
end

local function partial()
  set_missing(true)
  host.stub_flag("missing", "loan-interest", false)
  host.stub_flag("fact", "growth-seed-allowed", false)
  host.stub_flag("fact", "company-world", false)
  host.stub_flag("fact", "npc-world", false)
  host.stub_flag("fact", "membership-data", false)
  host.stub_flag("fact", "fine-phase-unknown", false)
  host.expect_string("register", "security-reset")
  host.expect_string("register", "offer-expiry")
  host.prepare()
  return nil
end

local function restored()
  set_missing(false)
  host.prepare()
  return nil
end

return { cases = cases, opening = opening, partial = partial, restored = restored }
