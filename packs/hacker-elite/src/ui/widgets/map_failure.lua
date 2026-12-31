-- SPDX-License-Identifier: GPL-3.0-or-later

local phases = { "action", "hover", "route-drawing", "update", "request" }

local function compose()
  for _, phase in ipairs(phases) do
    host.feedback(phase, "hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  end
  return nil
end

return { compose = compose }
