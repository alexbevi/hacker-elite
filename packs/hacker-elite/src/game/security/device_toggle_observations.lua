-- SPDX-License-Identifier: GPL-3.0-or-later

local system = (...).system_status

local function observe(index)
  host.observed(system.running(1), system.running(4, index))
  return nil
end

return {observe = observe}
