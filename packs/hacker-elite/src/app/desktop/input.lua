-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(event, speed)
  if event == "secondary-release" and speed > 0 then return "deselect-task" end
  return ""
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
