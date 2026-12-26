-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare()
  host.register_handler("company-growth", "hacker-elite:world.company-growth")
  host.register_handler("security-reset", "hacker-elite:world.security-reset")
  host.register_handler("mission-generation", "hacker-elite:missions.generate")
  host.register_handler("npc-dispatch", "hacker-elite:missions.npc-dispatch")
  host.register_handler("npc-attempt", "hacker-elite:missions.npc-attempt")
  host.register_handler("plot-scene", "hacker-elite:world.plot-scene")
  host.register_handler("hardware-warning", "hacker-elite:hardware.market")
  host.register_handler("hardware-install", "hacker-elite:hardware.market")
  host.register_handler("gateway-exchange", "hacker-elite:gateway.exchange")
  host.register_handler("bank-robbery", "hacker-elite:bank.robbery-outcome")
  host.register_handler("gateway-seizure-warning", "hacker-elite:world.gateway-seizure")
  host.register_handler("gateway-seizure", "hacker-elite:world.gateway-seizure")
  host.register_handler("arrest-warning", "hacker-elite:world.person-legal")
  host.register_handler("arrest", "hacker-elite:world.person-legal")
  host.register_handler("shot-by-feds-warning", "hacker-elite:world.person-legal")
  host.register_handler("shot-by-feds", "hacker-elite:world.person-legal")
  host.register_handler("mission-deadline", "hacker-elite:missions.deadline")
  host.register_handler("recent-hack-check", "hacker-elite:world.recent-hacks")
  host.register_handler("mission-due-check", "hacker-elite:missions.fine-expiry")
  host.register_handler("membership-fee", "hacker-elite:world.membership-fee")
  host.register_handler("offer-expiry", "hacker-elite:missions.expire")
  host.register_handler("loan-interest", "hacker-elite:bank.loan-interest")
  return nil
end

return {prepare = prepare}
