-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.schedule"
  host.test("opening", target, "")
  host.test("partial", target, "")
  host.test("restored", target, "")
  host.test("handlers", "hacker-elite:world.event-handlers", "")
  return nil
end

local opening_order = {
  "company-growth", "mission-generation", "security-reset",
  "mission-due-check", "recent-hack-check", "npc-dispatch",
  "membership-fee", "offer-expiry", "loan-interest"
}

local function offer_all(available)
  for _, kind in ipairs(opening_order) do
    host.stub_flag("available", kind, available)
  end
end

local function opening()
  offer_all(true)
  for _, kind in ipairs(opening_order) do
    host.expect_string("register", kind)
  end
  host.prepare()
  return nil
end

local function partial()
  offer_all(false)
  host.stub_flag("available", "offer-expiry", true)
  host.stub_flag("available", "security-reset", true)
  host.expect_string("register", "security-reset")
  host.expect_string("register", "offer-expiry")
  host.prepare()
  return nil
end

local function restored()
  offer_all(false)
  host.prepare()
  return nil
end

local function handlers()
  host.expect_strings("register_handler", "company-growth", "hacker-elite:world.company-growth")
  host.expect_strings("register_handler", "security-reset", "hacker-elite:world.security-reset")
  host.expect_strings("register_handler", "mission-generation", "hacker-elite:missions.generate")
  host.expect_strings("register_handler", "npc-dispatch", "hacker-elite:missions.npc-dispatch")
  host.expect_strings("register_handler", "npc-attempt", "hacker-elite:missions.npc-attempt")
  host.expect_strings("register_handler", "plot-scene", "hacker-elite:world.plot-scene")
  host.expect_strings("register_handler", "hardware-warning", "hacker-elite:hardware.market")
  host.expect_strings("register_handler", "hardware-install", "hacker-elite:hardware.market")
  host.expect_strings("register_handler", "gateway-exchange", "hacker-elite:gateway.exchange")
  host.expect_strings("register_handler", "bank-robbery", "hacker-elite:bank.robbery-outcome")
  host.expect_strings("register_handler", "gateway-seizure-warning", "hacker-elite:world.gateway-seizure")
  host.expect_strings("register_handler", "gateway-seizure", "hacker-elite:world.gateway-seizure")
  host.expect_strings("register_handler", "arrest-warning", "hacker-elite:world.person-legal")
  host.expect_strings("register_handler", "arrest", "hacker-elite:world.person-legal")
  host.expect_strings("register_handler", "shot-by-feds-warning", "hacker-elite:world.person-legal")
  host.expect_strings("register_handler", "shot-by-feds", "hacker-elite:world.person-legal")
  host.expect_strings("register_handler", "mission-deadline", "hacker-elite:missions.deadline")
  host.expect_strings("register_handler", "recent-hack-check", "hacker-elite:world.recent-hacks")
  host.expect_strings("register_handler", "mission-due-check", "hacker-elite:missions.fine-expiry")
  host.expect_strings("register_handler", "membership-fee", "hacker-elite:world.membership-fee")
  host.expect_strings("register_handler", "offer-expiry", "hacker-elite:missions.expire")
  host.expect_strings("register_handler", "loan-interest", "hacker-elite:bank.loan-interest")
  host.prepare()
  return nil
end

return { cases = cases, opening = opening, partial = partial, restored = restored, handlers = handlers }
