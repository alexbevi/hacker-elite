-- SPDX-License-Identifier: GPL-3.0-or-later

local function observe(date, address, active, attempts)
  if active > 19 then
    host.schedule_scene(date + 10, 5, 7)
    host.revelation_release()
    host.campaign_state_set("revelation-released", 1)
  end
  return nil
end

return { observe = observe }
