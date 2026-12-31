-- SPDX-License-Identifier: GPL-3.0-or-later

local durations = {
  analysing = 5000,
  playing = 8000,
}

local function deadline(phase, now)
  return math.floor(now + assert(durations[phase], "Unknown timed Voice Analyser phase"))
end

return { deadline = deadline }
