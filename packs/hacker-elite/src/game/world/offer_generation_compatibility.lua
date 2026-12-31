-- SPDX-License-Identifier: GPL-3.0-or-later

local function bind(owner, event, has_generation)
  local original = owner == "hacker-elite" and event == "mission-generation"
  if original or has_generation then
    host.bind("mission-generation", original)
    if host.has_feature("mission-generation-effects-v1") then
      host.bind("mission-generation-staged", false)
    end
  end
  return nil
end

return {bind = bind}
