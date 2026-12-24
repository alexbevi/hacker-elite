-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
  if operation == "onboarding.connect" then return "hacker-elite:initial-loading" end
  if operation == "loading.controls" then return "hacker-elite:loading-controls" end
  return "hacker-elite:login"
end

local function handle(operation, kind)
  if kind == "sequence" then return "login" end
  if kind == "published" then error("private-startup-rule") end
  return "onboarding.connect"
end

return { open = open, handle = handle, compose = function() return "none" end }
