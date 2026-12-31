-- SPDX-License-Identifier: GPL-3.0-or-later

local reset_policy = (...).security_reset_policy

local recurring = {
  { kind = "company-growth", seed_rule = "world.company-growth", cadence = "world.company-growth" },
  { kind = "mission-generation", fact = "company-world", cadence = "missions.generate" },
  { kind = "security-reset", cadence = reset_policy.rule },
  { kind = "mission-due-check", fact = "fine-phase-unknown", cadence = "missions.fine-expiry", initializes_phase = true },
  { kind = "recent-hack-check", fact = "company-world", calendar_start = true, cadence = "world.recent-hacks" },
  { kind = "npc-dispatch", fact = "npc-world", cadence = "missions.npc-dispatch" },
  { kind = "membership-fee", fact = "membership-data", calendar_start = true, cadence = "world.membership-fee" },
  { kind = "offer-expiry", cadence = "missions.expire" },
  { kind = "loan-interest", prepared_deadline = "interest_deadline" },
}

local function opening_deadline(event, new_world)
  if event.prepared_deadline then return host[event.prepared_deadline]() end
  local initial = new_world or event.calendar_start == true
  local opening_date = event.initializes_phase and host.event_initial_date or host.event_deadline
  local deadline = opening_date(event.cadence, initial)
  if event.calendar_start then assert(deadline > host.date(), "Calendar deadline must follow opening") end
  return deadline
end

local function eligible(event)
  if event.seed_rule then return host.company_growth_seed_allowed(event.seed_rule) end
  return not event.fact or host.fact(event.fact)
end

local function prepare()
  local new_world = host.fact("new-world")
  for _, event in ipairs(recurring) do
    if host.missing(event.kind) and eligible(event) then
      host.seed_event(event.kind, "", opening_deadline(event, new_world))
    end
  end
  return nil
end

return { prepare = prepare }
