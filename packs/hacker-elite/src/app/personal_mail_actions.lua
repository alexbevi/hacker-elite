-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(reading, action, argument)
  if action == (reading and "back" or "menu") and argument == "" then
    host.parent()
  elseif reading and action == "line" then
    host.scroll(argument)
  elseif not reading and (action == "view" or action == "cancel") then
    host[action](argument)
  end
  return nil
end

return {handle = handle}
