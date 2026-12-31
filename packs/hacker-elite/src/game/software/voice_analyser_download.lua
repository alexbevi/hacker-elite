-- SPDX-License-Identifier: GPL-3.0-or-later

local integer = host.ext_integer

local function update(required, completed, units)
  if completed >= math.max(1, required) then return true end
  if units == 0 then return false end
  if required == 0 then
    host.report_percentage(-2147483648)
  else
    local fraction = host.ext_div(integer(completed), integer(required))
    host.report_percentage(host.ext_truncate(host.ext_mul(fraction, integer(100))))
  end
  return false
end

return { update = update }
