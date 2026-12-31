-- SPDX-License-Identifier: GPL-3.0-or-later

local opening = (...).opening_events

local function deadline(kind, initial)
  local event = assert(opening.by_kind[kind], "Unknown legacy opening event")
  return opening.deadline(event, initial, event.cadence)
end

return {deadline = deadline}
