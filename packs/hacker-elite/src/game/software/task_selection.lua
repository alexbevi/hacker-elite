-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(event)
  return event == "launch" or event == "complete-target"
end

return {choose = choose}
