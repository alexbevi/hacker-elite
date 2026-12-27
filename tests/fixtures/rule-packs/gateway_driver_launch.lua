-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(title, version, category)
  if title == "Motion_Sensor" then return "unavailable" end
  if title == "Pack_Motion_Sensor" then
    return version == 2.5 and category == 2 and "motion-sensor" or "unavailable"
  end
  if title == "Gateway_Nuke" then
    return version == 1 and category == 2 and "self-destruct" or "unavailable"
  end
  return "legacy"
end

return {select = select}
