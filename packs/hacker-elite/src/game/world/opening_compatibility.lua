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

local function selectNamed()
  for version, events in ipairs(namedEvents) do
    if host.has_feature("world-schedule-stateless-v" .. version) then
      for _, event in ipairs(events) do
        host.allow_named(event)
      end
    end
  end
  return nil
end

return {select = selectNamed}
