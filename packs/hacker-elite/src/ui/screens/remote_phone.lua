-- SPDX-License-Identifier: GPL-3.0-or-later
local phone = (...).remote.prefix .. "phone."
local pickup = "sounds/phonepickup.wav"

local function open()
  return "call"
end

local function heading(id, key, argument, value, style, y, height)
  host.string_arg(argument, value)
  host.text(id, host.format(phone .. key), style, 80, y, 350, height, "", "")
end

local function compose(state, address, initial, count, selected, changed, person)
  heading("voicescreen_maintitle", "title", "person", person, "title", 60, 25)
  heading("voicescreen_subtitle", "subtitle", "address", address, "subtitle", 80, 20)
  host.caption_region("voicescreen_text", 40, 140, 300, 250, "", "")
  return "form"
end

local function transcript()
  local text = ""
  return function(phase, fragment, sound, delay)
    if fragment then text = text .. host.caption_text(phone .. fragment) end
    host.caption_cue(phase, text, sound, delay)
  end
end

local function ring(cue, answered, extra)
  local rings = (answered and 2 or 6) + extra
  for i = 1, rings do
    local phase = "ringing"
    if i == rings then phase = answered and "connecting" or "hung-up" end
    cue(phase, "ringing", "sounds/ringout.wav", 2500)
  end
end

local function speak(cue, voice, extra)
  cue("speaking", "connected", pickup, 1500)
  for remaining = 2 + extra, 0, -1 do
    local sample = "sounds/analyser/hello" .. voice .. "_" .. (remaining % 3) .. ".wav"
    cue(remaining == 0 and "hung-up" or "speaking", nil, sample, 2500)
  end
end

local function handle(state, event, answered, voice, ringRoll, speechRoll)
  if event ~= "start" then return "" end
  local cue = transcript()
  cue("ringing", "blank", "", 1000)
  ring(cue, answered, ringRoll)
  if answered then speak(cue, voice, speechRoll) end
  cue("complete", answered and "lost" or "unanswered", pickup, 0)
  return state
end

local function next_cue(cursor, deadline, now)
  if deadline < now then return cursor + 1 end
  return nil
end

local function cue_deadline(now, delay)
  if delay == 0 then return -1 end
  return (math.modf(now + delay))
end

return {
  open = open,
  compose = compose,
  handle = handle,
  next_cue = next_cue,
  cue_deadline = cue_deadline,
}
