-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_policies()
  host.bind("hacker-elite:desktop-frame", "hacker-elite:desktop-update", "hacker-elite:desktop-services")
  return nil
end

return {select = select_policies}
