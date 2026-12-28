-- SPDX-License-Identifier: GPL-3.0-or-later

local function follow(capability, selected, running)
  return capability ~= "defrag" and selected and running
end

return {follow = follow}
