-- SPDX-License-Identifier: GPL-3.0-or-later

local function open()
  host.pointer_events()
  return "idle"
end

local function handle(mode, event, key, x, y)
  assert(not host.pointer_events and key == "")
  if event == "press" then
    assert(mode == "idle" and x == 8 and y == 9)
    return "held"
  end
  if event == "move" then
    if mode == "idle" then
      host.defer_frame()
      return mode
    end
    assert(mode == "held" and x == 12 and y == 13)
    return "moved"
  end
  if event == "cancel" then
    assert((mode == "held" or mode == "moved") and x == 0 and y == 0)
    return "idle"
  end
  if event == "click" then
    assert(mode == "moved" and x == 12 and y == 13)
    host.command("plant", "bean")
    return "idle"
  end
  assert(event == "quit")
  host.close()
  host.defer_frame()
  return mode
end

local function compose(mode)
  local x, y = 4, 6
  if mode == "held" then x, y = 8, 9 end
  if mode == "moved" then x, y = 12, 13 end
  host.rect(x, y, 16, 12, 0x654321)
  if host.has("crop") then host.rect(8, 14, 3, 1, 0x10DD55) end
  return nil
end

return { open = open, handle = handle, compose = compose }
