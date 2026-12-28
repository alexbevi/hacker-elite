-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(code)
  if code:sub(1, #"log-deleter.") == "log-deleter." then
    host.notice("hacker-elite:log-deleter.error.title", "hacker-elite:log-deleter.error.body")
  else
    host.notice("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  end
  return "notice"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
