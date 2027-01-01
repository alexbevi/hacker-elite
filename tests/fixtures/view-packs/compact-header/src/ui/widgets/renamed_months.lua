-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  host.shape("clock", "button", 20, 3, 147, 15, "", "")
  host.date_caption("hacker-elite:calendar.long", true)

  local keys = {}
  for month = 1, 12 do
    keys[month] = "compact-header:month" .. month
  end
  host.date_months(table.unpack(keys))
  host.dialog("hacker-elite:hud.pause.title", "hacker-elite:hud.pause.body", "continue")
  return "form"
end

return {
  open = function() return "renamed-months" end,
  compose = compose,
  handle = function(state) return state end,
}
