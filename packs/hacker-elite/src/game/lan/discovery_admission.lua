-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(tool, phase, go, connected, has_target, completed)
  if go then return "start-scan" end
  if phase == "targeted" then return "start-target" end

  local scanning = phase == "scanning" or phase == "links"
  if tool == "scan" then
    if not scanning then return "hold" end
    if completed > 0 and not connected then return "retire" end
    return "advance"
  end

  if not connected and (scanning or (tool == "spoof" and has_target)) then
    return "retire"
  end
  if scanning then return "advance" end
  if phase == "finished" and (tool == "probe" or tool == "force") then return "clear-target" end
  return "hold"
end

return { choose = choose }
