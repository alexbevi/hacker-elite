-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(state, address, initial, count)
  host.list("reset ", 34, 120, 376, 17, 16, 15, "pick")
  host.scrollbar("rail", 415, 120, 255, "move", "", "", "")
  host.range(count, 0)
  host.show_scrollbar()
  for slot = 1, 15 do
    host.band(slot, false, 0x000029, 0x000018, 0xffffff)
  end
  return "list"
end

return {
  open = function() return "reset" end,
  handle = function() return "" end,
  compose = compose,
}
