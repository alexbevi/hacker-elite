-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(event, screen, _, key, repeated, interactive)
  if event == "close-request" then
    return "close"
  end
  if event == "function-key" and key == "F12" then
    return repeated and "ignore" or "close"
  end
  if interactive == false then return "deliver-quietly" end
  return screen
end

return { handle = handle }
