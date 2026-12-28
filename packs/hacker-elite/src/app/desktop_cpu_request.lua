-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(command, argument, available)
  local action
  if command == "show" and argument == "" then
    action = "show"
  elseif command == "priority" and (argument == "increase" or argument == "decrease") then
    action = argument
  else
    error("Invalid task action")
  end
  return available and action or ""
end

return { handle = handle }
