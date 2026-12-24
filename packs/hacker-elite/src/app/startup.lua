-- SPDX-License-Identifier: GPL-3.0-or-later
local decisions = {
  saved = {
    ["first-time"] = "onboarding.connect",
    returning = "login",
  },
  roster = {
    empty = "onboarding.connect",
    populated = "login",
  },
  published = {
    ["new-user"] = "first-time",
    login = "returning",
    resume = "returning",
    ["gateway-connected"] = "returning",
    ["gateway-booted"] = "returning",
    logoff = "returning",
  },
}

local function handle(kind, key)
  local choices = decisions[kind]
  return choices and choices[key] or ""
end

return { handle = handle }
