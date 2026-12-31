-- SPDX-License-Identifier: GPL-3.0-or-later

local rules = {
  ["company-growth"] = "world.company-growth",
  ["mission-generation"] = "missions.generate",
  ["recent-hack-check"] = "world.recent-hacks",
  ["security-reset"] = "world.security-reset",
  ["npc-dispatch"] = "missions.npc-dispatch",
  ["membership-fee"] = "world.membership-fee",
  ["offer-expiry"] = "missions.expire",
}

local function deadline(event, initial)
  if event == "loan-interest" then return host.interest_deadline() end
  if event == "mission-due-check" then return host.event_initial_date("missions.fine-expiry", initial) end

  local rule = assert(rules[event], "Unknown legacy opening event")
  local calendarStart = event == "recent-hack-check" or event == "membership-fee"
  local date = host.event_deadline(rule, initial or calendarStart)
  if calendarStart then assert(date > host.date(), "Calendar deadline must follow opening") end
  return date
end

return {deadline = deadline}
