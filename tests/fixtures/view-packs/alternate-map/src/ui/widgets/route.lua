-- SPDX-License-Identifier: GPL-3.0-or-later
local function wrap(compose)
  return function(state, part, ...)
    if part ~= "route" then return compose(state, part, ...) end
    local connected, count = ...
    local visible = count
    if state == "atlas" and count == 1 then visible = 2 end
    host.route_style(visible, connected and 1 or count, 0x55ddaa, 0xaa44ee, 1)
    return "form"
  end
end

return { wrap = wrap }
