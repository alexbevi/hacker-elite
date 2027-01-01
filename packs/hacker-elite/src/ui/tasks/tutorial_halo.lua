-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  local period, peak = 2000, 1000
  host.halo(3, period, peak, 0.85, 1.0, 1.0, 0.5, 0.0, 0.0, 0.0)
  host.pulse_point(0, 0.0)
  host.pulse_point(peak, 1.0)
  host.pulse_point(period, 0.0)
  return nil
end

return { compose = compose }
