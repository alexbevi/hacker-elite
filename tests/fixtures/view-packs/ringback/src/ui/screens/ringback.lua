-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "short"
end

local function compose()
  host.shape("marker", "frame", 60, 110, 80, 20, "", "")
  host.slide(10, 110, 200)
  host.caption_region("short_call", 60, 140, 280, 250, "", "")
  return "form"
end

local function handle(state, event, answered)
  assert(event == "start")
  local phone = "hacker-elite:remote.phone."
  host.caption_cue("ringing", host.caption_text(phone .. "blank"), "", 100)
  local caption = ""
  if answered then
    host.caption_cue("connecting", host.caption_text(phone .. "ringing"), "sounds/ringout.wav", 200)
    caption = host.caption_text(phone .. "connected")
    host.caption_cue("speaking", caption, "sounds/phonepickup.wav", 300)
  end
  host.caption_cue("hung-up", caption, "sounds/phonepickup.wav", 400)
  host.caption_cue("complete", host.caption_text(phone .. (answered and "lost" or "unanswered")), "sounds/close.wav", 0)
  return state
end

local function next_cue(cursor, deadline, now)
  if deadline <= now then return cursor + 1 end
  return nil
end

local function cue_deadline(now, delay)
  if delay == 0 then return -1 end
  return (math.modf(now + delay)) + 5
end

return {
  open = open,
  compose = compose,
  handle = handle,
  next_cue = next_cue,
  cue_deadline = cue_deadline,
}
