-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "original"
end

local function compose(state)
  host.caption_region("status", 40, 100, state == "replacement" and 360 or 300, 160, "", "")
  return "form"
end

local function handle(state)
  host.caption_cue("ready", host.caption_text("caption-cues:ready"), "", 10)
  host.caption_cue("busy", state == "replacement" and "Working again" or "Working",
                   "sounds/fixture.wav", state == "incompatible" and 20 or 10)
  host.caption_cue("done", "Finished", "", 0)
  return state
end

local function next_cue(cursor, deadline, now)
  if deadline < now then return cursor + 1 end
  return nil
end

local function cue_deadline(now, delay)
  if now == 99 then return -2 end
  if delay == 0 then return -1 end
  return now + delay
end

return {open = open, compose = compose, handle = handle, next_cue = next_cue, cue_deadline = cue_deadline}
