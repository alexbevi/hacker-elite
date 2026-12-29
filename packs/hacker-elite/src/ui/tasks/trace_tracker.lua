-- SPDX-License-Identifier: GPL-3.0-or-later

local text = "hacker-elite:trace-tracker.ui."
local phases = {"traced", "none", "begun", "progress", "imminent", "percentage", "seconds", "estimate"}
local actions = {close = "close", audio = "set-audio"}
local caption_arguments = {
  percentage = {"percentage", ""},
  seconds = {"seconds", ""},
  estimate = {"seconds", "estimate"},
}

local function compose(_, instance)
  local x, y, duration = 909, 753, 500
  host.region("tracetracker_display " .. instance, x, y, 100, 13, "", text .. "title")
  host.signal_gradient(-1.0, -1.0, 0.4, -1.0, -1.0, 0.7, 0.5)
  host.signal_style(100, 0.8, 0.7)
  host.live_caption(217)
  host.slide(25, 300, duration)

  host.image("tracetracker_close " .. instance, "close.tif", "close_h.tif", "close_c.tif",
    x + 100, y, 13, 13, 85, "close", text .. "close.tooltip")
  host.blend_image()
  host.slide(125, 300, duration)

  local audio_on, audio_off = "software/audioon.tif", "software/audiooff_c.tif"
  host.image("tracetracker_audio " .. instance, audio_on, audio_on, audio_off,
    x - 20, y, 20, 13, 85, "audio", text .. "audio.tooltip")
  host.blend_image()
  host.image_switch()
  host.slide(5, 300, duration)

  host.caption_phase("title", text .. "title", "", "")
  for _, phase in ipairs(phases) do
    local arguments = caption_arguments[phase]
    host.caption_phase(phase, text .. "status." .. phase, arguments and arguments[1] or "",
      arguments and arguments[2] or "")
  end
  host.cue("tracebleep.wav", 25)
  return "window"
end

local function handle(state, action, audio_enabled)
  local command = actions[action]
  if command == "set-audio" then
    host.command(command, audio_enabled and "off" or "on")
  elseif command then
    host.command(command, "")
  end
  return state
end

return {open = function() return "tracker" end, compose = compose, handle = handle}
