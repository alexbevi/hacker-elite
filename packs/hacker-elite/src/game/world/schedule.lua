-- SPDX-License-Identifier: GPL-3.0-or-later

local recurring = {
  { kind = "company-growth", fact = "growth-seed-allowed" },
  { kind = "mission-generation", fact = "company-world" },
  { kind = "security-reset" },
  { kind = "mission-due-check", fact = "fine-phase-unknown" },
  { kind = "recent-hack-check", fact = "company-world", calendar_start = true },
  { kind = "npc-dispatch", fact = "npc-world" },
  { kind = "membership-fee", fact = "membership-data", calendar_start = true },
  { kind = "offer-expiry" },
  { kind = "loan-interest" },
}

local function prepare()
  local new_world = host.fact("new-world")
  for _, event in ipairs(recurring) do
    if host.missing(event.kind) and (not event.fact or host.fact(event.fact)) then
      local deadline = host.deadline(event.kind, new_world or event.calendar_start == true)
      host.register(event.kind, deadline)
    end
  end
  return nil
end

return { prepare = prepare }
