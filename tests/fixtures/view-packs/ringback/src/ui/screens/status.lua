-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "availability"
end

local function compose(state, address, initial, count, selected, changed, ...)
  assert(state == "availability" and address ~= "" and select("#", ...) == 0)
  host.caption_region("fixture_status", 50, 140, 280, 70, "", "")
  return "form"
end

local function handle(state, event, ...)
  assert(event == "start" and select("#", ...) == 0)
  host.caption_cue("waiting", "Checking status", "", 100)
  host.caption_cue("ready", "Status ready", "", 0)
  return state
end

local function next_cue(cursor, deadline, now)
  if deadline < now then return cursor + 1 end
  return nil
end

local function cue_deadline(now, delay)
  if delay == 0 then return -1 end
  return now + delay
end

return {open = open, compose = compose, handle = handle, next_cue = next_cue, cue_deadline = cue_deadline}
