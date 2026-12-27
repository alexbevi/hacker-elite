-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(event, screen)
  if event == "close-request" or event == "close-shortcut" then
    return "close"
  end
  if event == "repeated-close-shortcut" then
    return "ignore"
  end
  return screen
end

return { handle = handle }
