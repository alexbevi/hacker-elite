-- SPDX-License-Identifier: GPL-3.0-or-later

local text = "hacker-elite:voice-analyser.ui."
local phases = {
  "awaiting-voice", "awaiting-data", "recording", "analysing",
  "analysed", "playing", "played", "downloading", "downloaded",
}

local function key(suffix)
  return text .. suffix
end

local function compose(_, instance)
  local function id(name)
    return "analyser_" .. name .. " " .. instance
  end

  host.text(id("title"), key("title"), "button", 200, 400, 275, 13, "select", key("move.tooltip"))
  host.text_ink(0xffffff)
  host.anchor("title", 1, 1)
  host.window_origin()

  host.gradient(id("text"), 200, 413, 188, 50, 0x08147c, 0x081400, 0x518ad7, "", "")
  host.anchor("status", 1, 13)
  host.live_body()

  host.gradient(id("analyser"), 388, 413, 100, 50, 0x000000, 0x000000, 0xffffff, "", "")
  host.sample_plot(50, 40, 0.7, 0.1, 0.0, -1.0, 0.0, 1.0)
  host.anchor("waveform", 188, 13)

  host.image(id("close"), "close.tif", "close_h.tif", "close_c.tif", 475, 400, 13, 13, 85,
    "close", key("close.tooltip"))
  host.blend_image()
  host.fit_image()
  host.image_label(key("close"))
  host.anchor("close", 276, 1)

  host.image(id("play"), "software/play.tif", "software/play_h.tif", "software/play_c.tif", 370, 445, 15, 15, 85,
    "play", key("play.tooltip"))
  host.blend_image()
  host.fit_image()
  host.anchor("play", 170, 45)
  host.play_control()
  host.control_order("title close status waveform play")

  host.timing(50, 1000)
  host.source_motion("float-rate")
  for _, phase in ipairs(phases) do
    host.caption_template(phase, key("status." .. phase))
  end
  host.caption_timing("awaiting-data", 0)
  host.caption_argument("downloading", "percentage", "percentage")
  return "window"
end

local function handle(state, action, ready)
  if action == "close" or action == "select" or (action == "play" and ready) then
    host.command(action, "")
  end
  return state
end

return {open = function() return "analyser" end, compose = compose, handle = handle}
