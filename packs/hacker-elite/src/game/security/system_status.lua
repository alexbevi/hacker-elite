-- SPDX-License-Identifier: GPL-3.0-or-later

local function running(kind, excluded)
  for index = 0, host.system_count() - 1 do
    if index ~= excluded and host.system_type(index) == kind
        and host.system_enabled(index) and not host.system_bypassed(index) then
      return true
    end
  end
  return false
end

local function monitor_active()
  return running(4)
end

return {running = running, monitor_active = monitor_active}
