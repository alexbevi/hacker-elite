-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(source, ...)
  assert((source == "login" or source == "gateway") and select("#", ...) == 0)
  return "hacker-elite:login.new-user.label"
end

local function compose(source, reason, ...)
  assert((source == "login" or source == "gateway") and select("#", ...) == 0)
  if source == "gateway" and reason == "no_storage" then return "hacker-elite:login.proceed.label" end
  if reason == "unsupported_format" then return "hacker-elite:login.proceed.label" end
  if reason == "invalid_name" then return "undeclared:message" end
  return false
end

return {open = open, compose = compose, handle = function() return "" end}
