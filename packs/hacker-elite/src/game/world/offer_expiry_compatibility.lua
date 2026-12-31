-- SPDX-License-Identifier: GPL-3.0-or-later

local function bind(owner, event)
  local original = owner == "hacker-elite" and event == "offer-expiry"
  if original or host.has_feature("mission-expiry-v1") then
    host.bind("offer-expiry", original)
    if host.has_feature("offer-expiry-effects-v1") then
      host.bind("offer-expiry-staged", false)
    end
  end
  return nil
end

return {bind = bind}
