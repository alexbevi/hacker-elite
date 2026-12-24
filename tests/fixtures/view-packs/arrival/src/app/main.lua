-- SPDX-License-Identifier: GPL-3.0-or-later
local screens = {
  login = "login",
  ["loading.controls"] = "loading-controls",
  ["onboarding.connect"] = "initial-loading",
}

local function open(operation)
  return "hacker-elite:" .. assert(screens[operation])
end

local function handle(operation, kind, key, x, y, repeated)
  if kind == "action" then return key end
  if kind == "sequence" and key == "return" then return "login" end
  assert(operation == "startup" and x == 0 and y == 0 and not repeated)
  if kind == "roster" then
    if key == "populated" then return "gateway.startup" end
    return "login"
  end
  if kind == "saved" then return "onboarding.connect" end
  assert(kind == "published")
  if key == "new-user" then return "returning" end
  assert(key == "login")
  return "first-time"
end

return { open = open, handle = handle, compose = function() return "none" end }
