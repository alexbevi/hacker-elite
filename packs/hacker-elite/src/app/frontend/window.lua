-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  host.window("hacker-elite:application.window.title", 1024, 768)
  return nil
end

return {compose = compose}
