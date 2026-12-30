-- SPDX-License-Identifier: GPL-3.0-or-later

local fills = (...).progress_fill

local function compose()
  host.border_outline(0.3, 0.3, 0.7, 1.0)
  host.border_opacity(217)
  fills.declare()
  return "palette"
end

local function empty()
  return ""
end

return {open = empty, compose = compose, handle = empty}
