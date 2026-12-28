-- SPDX-License-Identifier: GPL-3.0-or-later
local views = {
  login = "hacker-elite:login",
  ["profile.loading"] = "hacker-elite:profile-loading",
  ["profile.feedback"] = "hacker-elite:profile-feedback",
  report = "hacker-elite:obituary",
  quicksaves = "hacker-elite:quicksaves",
  appendix = "standalone-forms:appendix",
  broken = "standalone-forms:broken",
}

local function open(operation)
  if operation == "quicksaves" then host.collection("slots") end
  return views[operation] or ""
end

local function handle(operation, kind, key)
  if operation == "startup" then
    if kind == "published" then return "returning" end
    return "login"
  end
  if kind == "action" then return key end
  return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
