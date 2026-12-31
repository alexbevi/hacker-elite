-- SPDX-License-Identifier: GPL-3.0-or-later

local function feedback(phase)
  host.feedback(phase, "hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
end

local function compose()
  feedback("action")
  feedback("route-drawing")
  feedback("update")
  return nil
end

return { compose = compose, feedback = feedback }
