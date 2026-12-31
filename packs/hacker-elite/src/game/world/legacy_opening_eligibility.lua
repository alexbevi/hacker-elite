-- SPDX-License-Identifier: GPL-3.0-or-later

local function allow(event, eligible)
  if eligible and host.declared(event) and not host.queued(event) then host.allow(event) end
end

local function run()
  local company_world = host.fact("company-world")
  allow("company-growth", host.fact("growth-facts-known") and host.fact("growth-seed-allowed"))
  allow("mission-generation", company_world)
  allow("recent-hack-check", company_world)
  allow("security-reset", true)
  allow("mission-due-check", host.fact("fine-phase-unknown"))
  allow("npc-dispatch", host.fact("npc-world"))
  allow("membership-fee", host.fact("membership-data"))
  allow("offer-expiry", true)
  allow("loan-interest", true)
  return nil
end

return {run = run}
