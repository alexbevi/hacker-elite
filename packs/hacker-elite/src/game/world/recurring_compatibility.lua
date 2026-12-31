-- SPDX-License-Identifier: GPL-3.0-or-later

local rules = {
  {"recent-hack-check", "pack-event-cadence-v1", "recent-hacks-v1"},
  {"mission-due-check", "pack-fine-expiry-effects-v1", "fine-expiry-v2"},
  {"security-reset", "pack-security-reset-effects-v1", "security-reset-v3"},
  {"npc-dispatch", "pack-npc-dispatch-effects-v1"},
}

local function bindInterest(owner, name)
  if host.has_feature("pack-loan-interest-rule-v1") then return end
  if host.has_feature("bank-loan-interest-staged-v1") then
    host.bind("loan-interest-staged", false)
    return
  end
  local original = owner == "hacker-elite" and name == "loan-interest"
  if original or host.has_feature("bank-loan-interest-v3") then
    host.bind("loan-interest", original)
  end
end

local function bind(owner, name)
  for _, rule in ipairs(rules) do
    local event, modern, legacy = table.unpack(rule)
    if not host.has_feature(modern) then
      local original = owner == "hacker-elite" and name == event
      if original or (legacy and host.has_feature(legacy)) then
        host.bind(event, original)
      end
    end
  end
  bindInterest(owner, name)
  return nil
end

return {bind = bind}
