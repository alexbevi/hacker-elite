-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(phase, source, connected, present)
  if phase == "download-start" then
    return source == "unbound" and "hold" or "begin"
  end
  if not present or (source == "remote" and not connected) then return "retire" end
  return "transfer"
end

return {choose = choose}
