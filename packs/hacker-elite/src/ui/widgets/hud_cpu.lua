-- SPDX-License-Identifier: GPL-3.0-or-later
local captions = {
  File_Copier = "file-copier.ui.task.title",
  Dictionary_Hacker = "software.market.product.dictionary-hacker.name",
  Password_Breaker = "password-breaker.ui.task.title",
  Trace_Tracker = "trace-tracker.ui.task.title",
  Revelation = "revelation-release.ui.task.title",
  Faith = "faith.ui.title",
  Tutorial = "tutorial.ui.task.title",
}

local x, y, width = 335, 15, 100
local function scale()
  host.mask("svb_mask", x - 3, y - 4, width + 6, 11)
  host.label("svb_titlebar", "hacker-elite:hud.cpu.title", x, y - 15, width, 12)
  host.scale("svb_scalebar", "hacker-elite:hud.cpu.scale", x, y, width, 5)
end

local function row(index, title)
  local top = y + 8 + index * 15
  local caption = captions[title]
  local key = caption and "hacker-elite:" .. caption or ""
  host.mask("svb_priority_mask " .. index, x, top, width, 10)
  host.meter("svb_priority " .. index, key, x, top, width, 10, 500, "show")
  host.arrow("svb_decrease " .. index, "<", x - 11, top, 10, 10, "decrease")
  host.arrow("svb_increase " .. index, ">", x + width + 1, top, 10, 10, "increase")
end

local function compose(state, index, title, _, priority)
  if index < 0 then
    scale()
  else
    row(index, title)
    if host.restore_meter then host.restore_meter(priority) end
  end
  return "form"
end

local function handle(state, action)
  if action == "show" then
    host.command("show", "")
  elseif action == "increase" or action == "decrease" then
    host.command("priority", action)
  else
    return ""
  end
  return state
end

return { open = function() return "cpu" end, compose = compose, handle = handle }
