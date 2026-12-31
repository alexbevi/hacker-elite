-- SPDX-License-Identifier: GPL-3.0-or-later

local ready_captions = {
  analysing = "analysed",
  playing = "played",
  downloading = "downloaded",
}

local function handle()
  local version = host.task_version()
  local previous = host.previous_phase()
  local phase = host.phase()
  local work_units = host.work_units()
  if previous == "" then
    return version >= 2 and "awaiting-data" or "awaiting-voice"
  end
  if phase == "downloading" and (previous ~= phase or work_units > 0) then
    return "downloading"
  end
  if phase == previous then return "" end
  if phase == "ready" then return ready_captions[previous] or "" end
  if phase == "awaiting" then return "awaiting-voice" end
  if phase == "recording" or phase == "analysing" or phase == "playing" then return phase end
  return ""
end

local function compose()
  for _, recipe in ipairs({
    "awaiting-voice", "awaiting-data", "recording", "analysing", "analysed",
    "playing", "played", "downloading", "downloaded",
  }) do
    host.require_caption(recipe)
  end
  return "caption-requirements"
end

local function empty()
  return ""
end

return {open = empty, compose = compose, handle = handle}
