-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  if host.deadline() > 0 then host.wake(20) end
  return "overview"
end

local function handle(mode, event)
  if event == "quit" then host.close() end
  if event == "wake" then host.advance(1) end
  return mode
end

local function compose()
  host.rect(20, 12, 8, host.integer("height"), 0x00aaff)
  return nil
end

return { open = open, handle = handle, compose = compose }
