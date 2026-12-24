-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(_, _, _, count, _, _, recovery)
  assert(count == 5)
  if not recovery then
    host.shape("custom-slot", "button", 632, 3, 15, 15, "second", "")
    return "form"
  end
  host.shape("restore", "button", 720, 736, 24, 18, "first", "")
  host.shape("unavailable", "button", 750, 736, 24, 18, "second", "")
  host.shape("invalid", "button", 780, 736, 24, 18, "outside", "")
  return "form"
end

local function handle(state, action, recovery, present)
  local key = "hacker-elite:quicksave."
  if action == "selected" then
    assert(not recovery and not present)
    host.dialog(key .. "save", key .. "actions")
    host.choice(key .. "cancel", "")
    host.choice(key .. "save", "save")
    return state
  end
  if action == "confirmation" then
    host.dialog(key .. "title", key .. "saved")
    host.choice(key .. "delete", "delete")
    return state
  end
  local slots = { first = "1", second = "2", outside = "6" }
  host.command("select", slots[action])
  return state
end

return { open = function() return "moved" end, compose = compose, handle = handle }
