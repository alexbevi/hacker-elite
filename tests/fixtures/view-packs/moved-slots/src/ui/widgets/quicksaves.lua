-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(_, _, _, count, _, _, recovery)
  assert(recovery and count == 5)
  host.shape("restore", "button", 720, 736, 24, 18, "first", "")
  host.shape("unavailable", "button", 750, 736, 24, 18, "second", "")
  host.shape("invalid", "button", 780, 736, 24, 18, "outside", "")
  return "form"
end

local function handle(state, action)
  local slots = { first = "1", second = "2", outside = "6" }
  host.command("select", slots[action])
  return state
end

return { open = function() return "moved" end, compose = compose, handle = handle }
