-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(entry, checkpoint)
  if checkpoint == "connected" and entry == "resume" then
    return "session"
  end
  assert(checkpoint == "selected" and (entry == "published" or entry == "retry" or entry == "resume"),
    "Unknown onboarding checkpoint route")
  return "explanation"
end

return {handle = handle}
