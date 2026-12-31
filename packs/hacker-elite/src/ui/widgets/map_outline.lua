-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(style, width, height)
  local dashed = style == "dashed"
  local inset = dashed and 3 or 2
  local trailing = dashed and 1 or 0
  local left, top = -inset, -inset
  local right, bottom = width + trailing, height + trailing
  host.point(left, bottom)
  host.point(left, top)
  host.point(right, top)
  host.point(right, bottom)
  host.stroke(0xffffff, dashed)
  return nil
end

return { compose = compose }
