-- SPDX-License-Identifier: GPL-3.0-or-later

local bodies = {
  save = "hacker-elite:desktop.logoff.failed",
  clock = "hacker-elite:desktop.clock.failed",
}

local function handle(kind)
  host.notice("hacker-elite:ui.action.failed.title", bodies[kind] or "hacker-elite:ui.action.failed.body")
  return "notice"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
