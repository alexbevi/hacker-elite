-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "history"
end

local function handle(state, action)
  if action == "inspect" then
    host.command("target", "")
  elseif action == "scroll" then
    host.command("scroll", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, last, previous, base, offset, scroll)
  assert(state == "history" and site == "computer")
  assert(count == previous and base >= 0)
  if initial then
    local key = "hacker-elite:remote.logs.scroll."
    host.list("history ", 34, 120, 376, 17, 16, 15, "inspect")
    host.scrollbar("rail", 415, 120, 255, "move", key .. "up", key .. "track", key .. "down")
  end
  if scroll >= 0 then base, offset = last - scroll, scroll end
  host.anchor(base)
  host.range(count, offset)
  host.show_scrollbar()
  for slot = 1, 15 do
    host.band(slot, false, 0x000029, 0x000018, 0xffffff)
    if host.selected(offset + slot) then
      host.string_arg("source", "history")
      local index = offset + slot
      local first = host.value(index, "data1", 1)
      host.string_arg("description", first .. " " .. host.value(index, "data1", 2))
      host.line(host.format("hacker-elite:remote.logs.action.from"), 0, 0, 376, 16, 255)
    end
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
