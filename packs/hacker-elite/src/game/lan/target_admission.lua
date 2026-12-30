-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(tool, phase, kind, node, visibility, has_scan, lock_target)
  if phase == "scanning" or phase == "links" then return "ignore" end
  if tool == "spoof" and not has_scan then return "ignore" end
  if tool == "force" and not lock_target then
    return phase == "targeted" and "clear" or "ignore"
  end
  if phase == "finished" or (tool == "spoof" and phase == "failed") then
    return "retain-result"
  end
  return "place"
end

return { choose = choose }
