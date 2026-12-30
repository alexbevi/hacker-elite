-- SPDX-License-Identifier: GPL-3.0-or-later

local controls = (...).controls

local main = controls.panel({
  {id = "help", x = 28, y = 6, w = 12, h = 8},
  {id = "plant", x = 44, y = 6, w = 12, h = 8},
})
local help = controls.panel({
  {id = "back", x = 28, y = 18, w = 12, h = 8},
})

local function active_panel(focus)
  return focus == "back" and help or main
end

local function enabled(id)
  return id ~= "plant" or not host.has("crop")
end

local function open()
  assert(not require and not loadfile and not io)
  if host.deadline() > 0 then host.wake(50) end
  return "help"
end

local function handle(focus, event, key)
  if event == "quit" then
    host.close()
    host.defer_frame()
    return focus
  end
  if event == "wake" then
    host.advance(1)
    host.wake(50)
    return focus
  end

  local selected, action = active_panel(focus).input(focus, event, key, enabled)
  if action == "help" then return "back" end
  if action == "back" then return "help" end
  if action == "plant" then
    host.command("plant", "bean")
    host.wake(50)
    return "help"
  end
  if selected == focus then host.defer_frame() end
  return selected
end

local function compose(focus)
  host.rect(4, 6, 16, 12, 0x654321)
  local height = host.integer("height")
  if height > 0 then host.rect(8, 15 - height, 3, height, 0x10DD55) end
  active_panel(focus).compose(focus, enabled)
  return nil
end

return {open = open, handle = handle, compose = compose}
