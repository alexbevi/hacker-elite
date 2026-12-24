-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:map."

local function transition()
  host.transition_sound("close.wav", 25)
end

return {
  key = key,
  disconnectLabel = key .. "disconnect.label",
  disconnectTip = key .. "disconnect.tooltip",
  transition = transition,
}
