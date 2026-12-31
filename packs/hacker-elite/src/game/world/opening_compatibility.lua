-- SPDX-License-Identifier: GPL-3.0-or-later

local namedEvents = {
  {"company-growth", "membership-fee"},
  {"offer-expiry"},
  {"mission-generation"},
  {"security-reset"},
  {"npc-dispatch"},
  {"mission-due-check"},
  {"recent-hack-check"},
  {"loan-interest"},
}

local function declare()
  for _, events in ipairs(namedEvents) do
    for _, event in ipairs(events) do
      host.declare(event)
    end
  end
  return nil
end

local function selectNamed()
  for version, events in ipairs(namedEvents) do
    if host.has_feature("world-schedule-stateless-v" .. version) then
      for _, event in ipairs(events) do
        if host.declared(event) then host.allow_named(event) end
      end
    end
  end
  return nil
end

return {run = declare, select = selectNamed}
