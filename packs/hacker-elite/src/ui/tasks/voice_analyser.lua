-- SPDX-License-Identifier: GPL-3.0-or-later

local text = "hacker-elite:voice-analyser.ui."
local controls = {
  {"title", "title", 200, 400, 275, 13, 1, 1, "select", "title", "move.tooltip"},
  {"close", "close", 475, 400, 13, 13, 276, 1, "close", "close", "close.tooltip"},
  {"status", "text", 200, 413, 188, 50, 1, 13, "", "", ""},
  {"waveform", "analyser", 388, 413, 100, 50, 188, 13, "", "", ""},
  {"play", "play", 370, 445, 15, 15, 170, 45, "play", "", "play.tooltip"},
}
local phases = {
  "awaiting-voice", "awaiting-data", "recording", "analysing",
  "analysed", "playing", "played", "downloading", "downloaded",
}

local function key(suffix)
  return suffix ~= "" and text .. suffix or ""
end

local function compose(_, instance)
  for _, control in ipairs(controls) do
    local role, name, x, y, width, height, dx, dy, action, label, tip = table.unpack(control)
    host.control(role, "analyser_" .. name .. " " .. instance, x, y, width, height, dx, dy,
      action, key(label), key(tip))
  end
  host.sprites("close", "close.tif", "close_h.tif", "close_c.tif")
  host.sprites("play", "software/play.tif", "software/play_h.tif", "software/play_c.tif")
  for _, phase in ipairs(phases) do
    host.caption(phase, text .. "status." .. phase)
  end
  return "window"
end

local function handle(state, action, ready)
  if action == "close" or action == "select" or (action == "play" and ready) then
    host.command(action, "")
  end
  return state
end

return {open = function() return "analyser" end, compose = compose, handle = handle}
