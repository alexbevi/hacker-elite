-- SPDX-License-Identifier: GPL-3.0-or-later

local drivers = {
  Motion_Sensor = "motion-sensor",
  Gateway_Nuke = "self-destruct",
}

local function select(title, version, category)
  local device = drivers[title]
  if not device then return "legacy" end
  if version ~= 1 or category ~= 2 then return "unavailable" end
  return device
end

return {select = select}
