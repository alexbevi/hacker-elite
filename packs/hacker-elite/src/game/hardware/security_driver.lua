-- SPDX-License-Identifier: GPL-3.0-or-later

local titles = {"Gateway_Nuke", "Motion_Sensor"}

local function describe(kind)
  host.driver(titles[kind], 1, 1.0)
  return nil
end

return {describe = describe}
