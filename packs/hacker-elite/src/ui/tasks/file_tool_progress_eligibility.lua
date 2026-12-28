-- SPDX-License-Identifier: GPL-3.0-or-later

local function eligible(capability, phase, slot)
  if capability == "file-copier" then return phase ~= "source" end
  if capability == "log-deleter" or capability == "log-undeleter" then return slot >= 0 end
  return phase ~= "target"
end

return {eligible = eligible}
