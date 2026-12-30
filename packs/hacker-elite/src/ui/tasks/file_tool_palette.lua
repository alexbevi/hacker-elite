-- SPDX-License-Identifier: GPL-3.0-or-later

local fills = (...).progress_fill

local function compose()
  host.border("normal", 0.2, 0.2, 0.4, 0.3, 0.3, 0.5)
  host.border("hover", 0.2, 0.2, 0.5, 0.5, 0.5, 0.6)
  host.border("pressed", 0.5, 0.5, 0.6, 0.7, 0.7, 0.6)
  host.border_outline(0.3, 0.3, 0.7)
  fills.declare()
  return "palette"
end

local function empty()
    return ""
end

return {open = empty, handle = empty, compose = compose}
