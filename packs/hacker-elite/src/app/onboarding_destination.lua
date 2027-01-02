-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(entry, checkpoint, connection_event)
  if checkpoint == "connected" and entry == "resume" then
    assert(connection_event == nil or connection_event == "complete" or connection_event == "retry",
      "Unknown gateway handoff")
    return "session"
  end
  assert(checkpoint == "selected" and (entry == "published" or entry == "retry" or entry == "resume"),
    "Unknown onboarding checkpoint route")
  return "explanation:gateway.selected"
end

return {handle = handle}
