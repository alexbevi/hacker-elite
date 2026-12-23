-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "history"
end

local function handle(state, action)
  if action ~= "inspect" then return "" end
  host.command("target", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, last, previous, base, offset)
  assert(state == "history" and site == "computer")
  assert(count == previous and base >= 0)
  if initial then
    host.list("history ", 34, 120, 376, 17, 16, 15, "inspect")
    local key = "hacker-elite:remote.logs.scroll."
    host.scrollbar("rail", 415, 120, 255, "move", key .. "up", key .. "track", key .. "down")
  end
  host.anchor(base)
  host.range(count, offset)
  host.show_scrollbar()
  for slot = 1, 15 do
    host.band(slot, false, 0x000029, 0x000018, 0xffffff)
    if host.selected(offset + slot) then
      host.line(host.cell(offset + slot, "description"), 0, 0, 376, 16, 255)
    end
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
