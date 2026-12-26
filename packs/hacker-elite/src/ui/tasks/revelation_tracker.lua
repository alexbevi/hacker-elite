-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:revelation-tracker.ui."

local function open(now)
  host.wake_at((now + 4000 - now % 1000) & 0xffffffff)
  return ""
end

local function compose(_, instance)
  local function id(part)
    return "revelation_tracker_" .. part .. " " .. instance
  end

  host.shape(id("panel"), "flat-panel", 56, 116, 334, 244, "", "")
  host.text(id("title"), key .. "title", "button", 64, 124, 246, 24, "title", "")
  host.text(id("close"), key .. "close", "button", 318, 124, 64, 24, "close", "")
  host.document(id("list"), 64, 156, 318, 196, key .. "listening",
    key .. "scroll-up", key .. "scroll-track", key .. "scroll-down")
  return "window"
end

local function report(known, count)
  local heading = not known and "unknown" or (count > 0 and "infected" or "clear")
  local lines = { host.format(key .. heading, 0) }
  for index = 1, count do
    if host.version(index) > 0 then
      local entry = host.dated(index) and "entry" or "entry-undated"
      lines[#lines + 1] = host.format(key .. entry, index)
    end
  end
  host.report(table.concat(lines, "\n"), #lines == 1)
end

local function handle(state, action, known, count)
  if action == "report" then
    report(known, count)
  elseif action == "title" then
    host.command("select", "")
  elseif action == "close" then
    host.command("close", "")
  end
  return state
end

return {open = open, compose = compose, handle = handle}
