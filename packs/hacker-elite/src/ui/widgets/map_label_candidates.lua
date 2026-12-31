-- SPDX-License-Identifier: GPL-3.0-or-later

local function candidates(_, _, marker_width, marker_height, width, height)
  local centered = -(width // 2)
  host.candidate(centered, -height - 1)
  host.candidate(centered, marker_height)
  host.candidate(marker_width, marker_height)
  host.candidate(marker_width + 1, 0)
  host.candidate(marker_width, 1 - height)
  host.candidate(-width, 1 - height)
  host.candidate(-width - 2, 0)
  host.candidate(-width, marker_height)
  return nil
end

return { candidates = candidates }
