-- SPDX-License-Identifier: GPL-3.0-or-later

local indefinite = -2147483648

local function width(required, completed, scale, offset)
  if required == 0 then return indefinite end

  local ratio = host.ext_div(host.ext_integer(completed), host.ext_integer(required))
  local pixels = host.ext_mul(ratio, host.ext_integer(scale))
  if offset ~= 0 then pixels = host.ext_add(pixels, host.ext_integer(offset)) end
  local integer = host.ext_number
  if host.ext_compare(pixels, integer(2147483648.0)) >= 0 or
     host.ext_compare(pixels, integer(-2147483649.0)) <= 0 then
    return indefinite
  end
  return host.ext_truncate(pixels)
end

return { width = width }
