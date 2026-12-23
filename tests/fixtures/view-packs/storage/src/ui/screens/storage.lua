-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "storage"
end

local commands = {use = "target", inspect = "target", scroll = "scroll", leave = "close"}

local function handle(state, action)
  local command = commands[action]
  if not command then return "" end
  host.command(command, "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, offset)
  assert(state == "storage" and site == "test")
  host.list("block ", 34, 120, 376, 17, 16, 15, "use")
  host.scrollbar("rail", 415, 120, 255, "move", "", "", "")
  host.range(count, offset)
  if count >= 15 then host.show_scrollbar() end
  for slot = 1, math.min(15, count - offset) do
    local index = offset + slot
    host.band(slot, false, 0x000029, 0x000018, 0xffffff)
    local label = host.selected(index) and host.cell(index, "name") or "hacker-elite:remote.files.free-space"
    host.column_line(label, 0, 376)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
