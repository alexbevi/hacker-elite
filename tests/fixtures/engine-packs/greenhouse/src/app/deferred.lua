-- SPDX-License-Identifier: GPL-3.0-or-later

local function open()
  assert(not host.defer_frame)
  return "bare"
end

local function handle(mode, event, key)
  if event == "key" then
    host.defer_frame()
    host.command(key == "Space" and "plant" or "unknown", "bean")
    host.wake(10)
    return "planted"
  end
  if event == "wake" and mode == "planted" then
    host.defer_frame()
    host.advance(2)
    host.wake(10)
    return "grown"
  end
  if event == "wake" then
    assert(mode == "grown" and host.integer("height") == 3)
    return "ready"
  end
  assert(event == "quit")
  host.defer_frame()
  host.close()
  return mode
end

local function compose(mode)
  assert(not host.defer_frame)
  assert(mode == "bare" or mode == "ready")
  host.rect(4, 6, 16, 12, 0x654321)
  if mode == "ready" then host.rect(8, 12, 3, host.integer("height"), 0x10DD55) end
  return nil
end

return { open = open, handle = handle, compose = compose }
