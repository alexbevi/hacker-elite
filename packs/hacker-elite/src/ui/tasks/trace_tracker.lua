-- SPDX-License-Identifier: GPL-3.0-or-later

local text = "hacker-elite:trace-tracker.ui."
local phases = {"traced", "none", "begun", "progress", "imminent", "percentage", "seconds", "estimate"}
local actions = {close = "close", audio = "toggle-audio"}

local function compose(_, instance)
  host.control("display", "tracetracker_display " .. instance, 25, 300, 100, 13, 0, 0, "", "", text .. "title")
  host.control("close", "tracetracker_close " .. instance, 125, 300, 13, 13, 100, 0, "close", "",
    text .. "close.tooltip")
  host.control("audio", "tracetracker_audio " .. instance, 5, 300, 20, 13, -20, 0, "audio", "",
    text .. "audio.tooltip")
  host.entrance(909, 753, 500)
  host.sprites("close", "close.tif", "close_h.tif", "close_c.tif")
  host.sprites("audio-on", "software/audioon.tif", "software/audioon_h.tif", "software/audioon_c.tif")
  host.sprites("audio-off", "software/audiooff.tif", "software/audiooff_h.tif", "software/audiooff_c.tif")
  host.caption("title", text .. "title")
  for _, phase in ipairs(phases) do
    host.caption(phase, text .. "status." .. phase)
  end
  host.beep("sounds/tracebleep.wav", 25)
  return "window"
end

local function handle(state, action)
  local command = actions[action]
  if command then
    host.command(command, "")
  end
  return state
end

return {open = function() return "tracker" end, compose = compose, handle = handle}
