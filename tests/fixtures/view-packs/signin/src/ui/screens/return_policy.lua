-- SPDX-License-Identifier: GPL-3.0-or-later
local layout = (...).layout

local function compose(state, address, initial, ...)
  if initial then host.return_action() end
  return layout.compose(state, address, initial, ...)
end

local function handle(state, action, running, repeated)
  if action == "return" then return "" end
  if action == "keypad-enter" then
    if repeated then return "" end
    action = "enter"
  end
  return layout.handle(state, action)
end

return {open = layout.open, compose = compose, handle = handle}
