-- SPDX-License-Identifier: GPL-3.0-or-later

local function active()
  for index = 0, host.system_count() - 1 do
    if host.system_type(index) == 4 and host.system_enabled(index) and not host.system_bypassed(index) then
      return true
    end
  end
  return false
end

return {active = active}
