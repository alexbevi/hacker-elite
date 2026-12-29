-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(event, owner)
  if owner == "tutorial" and (event == "motion" or event == "primary-release") then
    return "capture"
  end
  return "desktop"
end

return { route = route }
