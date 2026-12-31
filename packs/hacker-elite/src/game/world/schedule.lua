-- SPDX-License-Identifier: GPL-3.0-or-later

local completion = (...).opening_schedule_completion
local opening = (...).opening_events
local reset_policy = (...).security_reset_policy

local function initialize_mission_due_phase(event, new_world)
  if host.mission_due_phase() ~= "unknown" then return end
  local deadline = opening.deadline(event, new_world, event.cadence)
  host.initialize_mission_due_phase(deadline ~= 0, deadline)
end

local function prepare()
  local new_world = host.fact("new-world")
  for _, event in ipairs(opening.events) do
    if host.missing(event.kind) then
      if event.initializes_phase then
        initialize_mission_due_phase(event, new_world)
      elseif not event.seed_check or host[event.seed_check](event.seed_rule) then
        local cadence = event.cadence
        if event.kind == "security-reset" then cadence = reset_policy.rule end
        host.seed_event(event.kind, "", opening.deadline(event, new_world, cadence))
      end
    end
  end
  return completion.complete()
end

return { prepare = prepare }
