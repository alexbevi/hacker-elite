-- SPDX-License-Identifier: GPL-3.0-or-later

local progress = (...).extended_progress

local function handle(before, after, stage, required, completed)
  assert(required >= 0 and completed >= 0, "Invalid progress counters")
  local analyze = stage == "analyze"
  host.set_width(progress.width(required, completed, analyze and 40 or 80, analyze and 0 or 40))
  if before ~= after and (after == "success" or after == "failed") then
    return after
  end
  return ""
end

return { handle = handle }
