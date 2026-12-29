-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(bank, action, argument, director, administrator)
  if bank and action == "back" and (argument == "" or argument == "bank.public-menu") then
    return "bank.public-menu"
  end
  if action == "add" and (argument == "director" or argument == "administrator") then
    return argument
  end
  return ""
end

return {handle = handle}
