-- SPDX-License-Identifier: GPL-3.0-or-later

local events = {
  { kind = "company-growth", named_version = 1, cadence = "world.company-growth",
    seed_check = "company_growth_seed_allowed", seed_rule = "world.company-growth" },
  { kind = "mission-generation", named_version = 3, cadence = "missions.generate",
    seed_check = "mission_generation_seed_allowed", seed_rule = "missions.generation-opening" },
  { kind = "security-reset", named_version = 4, cadence = "world.security-reset" },
  { kind = "mission-due-check", named_version = 6, cadence = "missions.fine-expiry", initializes_phase = true },
  { kind = "recent-hack-check", named_version = 7, cadence = "world.recent-hacks", calendar_start = true,
    seed_check = "recent_hack_seed_allowed", seed_rule = "world.recent-hacks-opening" },
  { kind = "npc-dispatch", named_version = 5, cadence = "missions.npc-dispatch",
    seed_check = "npc_dispatch_seed_allowed", seed_rule = "missions.npc-dispatch-opening" },
  { kind = "membership-fee", named_version = 1, cadence = "world.membership-fee", calendar_start = true,
    seed_check = "membership_fee_seed_allowed", seed_rule = "world.membership-fee-opening" },
  { kind = "offer-expiry", named_version = 2, cadence = "missions.expire" },
  { kind = "loan-interest", named_version = 8, prepared_deadline = "interest_deadline" },
}

local by_kind, by_named_version, named_versions = {}, {}, {}
for _, event in ipairs(events) do
  by_kind[event.kind] = event
  local version = event.named_version
  local names = by_named_version[version]
  if not names then
    names = {}
    by_named_version[version] = names
    named_versions[#named_versions + 1] = version
  end
  names[#names + 1] = event.kind
end
table.sort(named_versions)

local function deadline(event, new_world, cadence)
  if event.prepared_deadline then return host[event.prepared_deadline]() end
  if event.initializes_phase then return host.event_initial_date(cadence, new_world) end

  local initial = new_world or event.calendar_start == true
  local date = host.event_deadline(cadence, initial)
  if event.calendar_start then assert(date > host.date(), "Calendar deadline must follow opening") end
  return date
end

return {
  events = events,
  by_kind = by_kind,
  by_named_version = by_named_version,
  named_versions = named_versions,
  deadline = deadline,
}
