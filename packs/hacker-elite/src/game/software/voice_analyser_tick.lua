-- SPDX-License-Identifier: GPL-3.0-or-later

local routes = {
  awaiting = "phone",
  recording = "phone",
  analysing = "timed",
  ready = "idle",
  playing = "timed",
  ["download-start"] = "download",
  downloading = "download",
  stored = "ready",
}

local function choose(phase)
  local route = routes[phase]
  assert(route, "Unknown Voice Analyser phase")
  return route
end

return {choose = choose}
