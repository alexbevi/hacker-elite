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
  host.cue("ringing", phone .. "blank", "", 100)
  if answered then
    host.cue("connecting", phone .. "ringing", "sounds/ringout.wav", 200)
    host.cue("speaking", phone .. "connected", "sounds/phonepickup.wav", 300)
  end
  host.cue("hung-up", "", "sounds/phonepickup.wav", 400)
  host.cue("complete", phone .. (answered and "lost" or "unanswered"), "sounds/close.wav", 0)
  return state
end

return { open = open, handle = handle, compose = compose }
