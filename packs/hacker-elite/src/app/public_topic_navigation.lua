-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(site, phase, topic, action, argument, launch_ready)
  if phase == "index" then
    if action == "topic" then return argument end
  elseif action == "menu" and argument == "" then
    return "index"
  elseif action == "exercise" and launch_ready then
    return "exercise"
  end
  return ""
end

return {handle = handle}
