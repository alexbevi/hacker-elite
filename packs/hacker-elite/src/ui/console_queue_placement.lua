-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(action)
  if action == "submit" then return "back" end
  return "front"
end

local function empty()
  return ""
end

return { open = empty, handle = handle, compose = empty }
