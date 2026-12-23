-- SPDX-License-Identifier: GPL-3.0-or-later

local recurring = {
  "company-growth",
  "mission-generation",
  "security-reset",
  "mission-due-check",
  "recent-hack-check",
  "npc-dispatch",
  "membership-fee",
  "offer-expiry",
  "loan-interest"
}

local function prepare()
  for _, kind in ipairs(recurring) do
    if host.available(kind) then
      host.register(kind)
    end
  end
  return nil
end

return { prepare = prepare }
