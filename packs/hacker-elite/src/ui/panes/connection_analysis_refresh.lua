-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(connection_changed, timer_due, indicator_changed)
  if connection_changed then return "restart" end
  if timer_due then return "advance" end
  if indicator_changed then return "redraw" end
  return "hold"
end

return { select = select }
