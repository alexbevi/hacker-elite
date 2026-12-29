-- SPDX-License-Identifier: GPL-3.0-or-later

local function initialize()
  host.set_campaign_program_version("revelation", 0.2)
  host.set_campaign_program_version("faith", 0.0)
  host.campaign_state_set("faction", 0)
  local hour = (host.random(0, 0x7fffffff) * 12) >> 31
  host.schedule_scene(host.date(2010, 3, 25, hour), 1, 2)
  return nil
end

return { initialize = initialize }
