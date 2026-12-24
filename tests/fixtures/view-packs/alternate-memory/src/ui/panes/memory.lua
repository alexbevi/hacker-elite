-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "compact"
end

local function compose(_, _, initial, count)
  if initial then
    host.close_sound("close.wav", 40)
    host.text("dismiss_memory", "hacker-elite:desktop.memory.title", "button", 740, 190, 160, 18, "back", "")
    host.list("compact_", 740, 220, 180, 20, 16, 2, "inspect")
    host.strip_style("blue", 0, 0.0, 0.0, 1.0, 0.1, 0.1, 0.8, 0.5, 0.5, 1.0, 255)
  end
  host.range(count, math.max(0, count - 2))
  host.strip("blue", 0, false, false)
  host.strip("", 0, false, false)
  return "list"
end

local function handle(state, action)
  if action ~= "back" then return "" end
  host.command("close", "")
  return state
end

return { open = open, compose = compose, handle = handle }
