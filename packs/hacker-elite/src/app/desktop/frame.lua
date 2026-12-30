-- SPDX-License-Identifier: GPL-3.0-or-later

local function update()
  if host.presentation_timers()
      and host.update_world()
      and host.update_presentation()
      and host.service_desktop() then
    return "updated"
  end
  return "retired"
end

return { update = update }
