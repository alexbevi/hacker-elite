-- SPDX-License-Identifier: GPL-3.0-or-later

local recurring = {
  { kind = "company-growth", fact = "growth-seed-allowed", cadence = "world.company-growth" },
  { kind = "mission-generation", fact = "company-world", cadence = "missions.generate" },
  { kind = "security-reset", cadence = "world.security-reset" },
  { kind = "mission-due-check", fact = "fine-phase-unknown", cadence = "missions.fine-expiry", initializes_phase = true },
  { kind = "recent-hack-check", fact = "company-world", calendar_start = true, cadence = "world.recent-hacks" },
  { kind = "npc-dispatch", fact = "npc-world", cadence = "missions.npc-dispatch" },
  { kind = "membership-fee", fact = "membership-data", calendar_start = true, cadence = "world.membership-fee" },
  { kind = "offer-expiry", cadence = "missions.expire" },
  { kind = "loan-interest" },
}

local function prepare()
  local new_world = host.fact("new-world")
  for _, event in ipairs(recurring) do
    if host.missing(event.kind) and (not event.fact or host.fact(event.fact)) then
      local initial = new_world or event.calendar_start == true
      if event.cadence then
        local opening_date = event.initializes_phase and host.event_initial_date or host.event_deadline
        local deadline = opening_date(event.cadence, initial)
        if event.calendar_start then assert(deadline > host.date(), "Calendar deadline must follow opening") end
        host.seed_event(event.kind, "", deadline)
      else
        host.register(event.kind, host.deadline(event.kind, initial))
      end
    end
  end
  return nil
end

return { prepare = prepare }
