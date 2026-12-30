-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_handoff()
  host.bind("hacker-elite:desktop-dialler-completion", "hacker-elite:desktop-dialler-arrival")
  return nil
end

return {select = select_handoff}
