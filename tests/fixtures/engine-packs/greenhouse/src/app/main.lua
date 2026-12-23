-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  assert(not io and not host.set_integer and not host.schedule)
  if host.deadline() > 0 then host.wake(50) end
  return "idle"
end

local function handle(mode, event, key, x, y)
  if event == "quit" then
    host.close()
  elseif event == "key" and key == "Space" then
    return "plant"
  elseif event == "click" and mode == "plant" and x >= 4 and x < 20 and y >= 6 and y < 18 then
    host.command("plant", "bean")
    host.wake(50)
    return "idle"
  elseif event == "wake" then
    host.advance(1)
    host.wake(50)
  end
  return mode
end

local function compose(mode)
  assert(not host.command and not host.advance)
  local soil = mode == "plant" and 0xffbb20 or 0x654321
  host.rect(4, 6, 16, 12, soil)
  local height = host.integer("height")
  if height > 0 then host.rect(8, 15 - height, 3, height, 0x10dd55) end
  return nil
end

return { open = open, handle = handle, compose = compose }
