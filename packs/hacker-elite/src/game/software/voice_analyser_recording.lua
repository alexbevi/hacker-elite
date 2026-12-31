-- SPDX-License-Identifier: GPL-3.0-or-later

local transitions = {
  awaiting = { speaking = "record" },
  recording = { unavailable = "cancel", ["hung-up"] = "analyse" },
}

local function choose(phase, observation)
  return transitions[phase][observation] or "hold"
end

return { choose = choose }
