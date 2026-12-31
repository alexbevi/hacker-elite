-- SPDX-License-Identifier: GPL-3.0-or-later

local reset_policy = (...).security_reset_policy

local function can_seed_growth()
  return host.company_growth_seed_allowed("world.company-growth")
end

local function can_seed_mission_generation()
  return host.mission_generation_seed_allowed("missions.generation-opening")
end

local function can_seed_recent_hack_check()
  return host.recent_hack_seed_allowed("world.recent-hacks-opening")
end

local function can_seed_npc_dispatch()
  return host.npc_dispatch_seed_allowed("missions.npc-dispatch-opening")
end

local function can_seed_membership_fee()
  return host.membership_fee_seed_allowed("world.membership-fee-opening")
end

local function initialize_mission_due_phase(new_world)
  if host.mission_due_phase() ~= "unknown" then return end
  local deadline = host.event_initial_date("missions.fine-expiry", new_world)
  host.initialize_mission_due_phase(deadline ~= 0, deadline)
end

local recurring = {
  { kind = "company-growth", eligible = can_seed_growth, cadence = "world.company-growth" },
  { kind = "mission-generation", eligible = can_seed_mission_generation, cadence = "missions.generate" },
  { kind = "security-reset", cadence = reset_policy.rule },
  { kind = "mission-due-check", initialize = initialize_mission_due_phase },
  { kind = "recent-hack-check", eligible = can_seed_recent_hack_check, calendar_start = true, cadence = "world.recent-hacks" },
  { kind = "npc-dispatch", eligible = can_seed_npc_dispatch, cadence = "missions.npc-dispatch" },
  { kind = "membership-fee", eligible = can_seed_membership_fee, calendar_start = true, cadence = "world.membership-fee" },
  { kind = "offer-expiry", cadence = "missions.expire" },
  { kind = "loan-interest", prepared_deadline = "interest_deadline" },
}

local function opening_deadline(event, new_world)
  if event.prepared_deadline then return host[event.prepared_deadline]() end
  local initial = new_world or event.calendar_start == true
  local deadline = host.event_deadline(event.cadence, initial)
  if event.calendar_start then assert(deadline > host.date(), "Calendar deadline must follow opening") end
  return deadline
end

local function prepare()
  local new_world = host.fact("new-world")
  for _, event in ipairs(recurring) do
    if host.missing(event.kind) then
      if event.initialize then
        event.initialize(new_world)
      elseif not event.eligible or event.eligible() then
        host.seed_event(event.kind, "", opening_deadline(event, new_world))
      end
    end
  end
  host.apply_recurring_events()
  host.admit_campaign_scenes()
  host.prepare_pack_simulations()
  return nil
end

return { prepare = prepare }
