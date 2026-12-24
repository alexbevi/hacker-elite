-- SPDX-License-Identifier: GPL-3.0-or-later
local icon = (...).hud_icon.draw
local key = "hacker-elite:hud.toolbar."
local panes = {
  { name = "hardware" },
  { name = "memory" },
  { name = "status" },
  { name = "finance" },
  { name = "send-mail", id = "sendmail", image = "newmail" },
  { name = "connection-analysis", id = "analyser", upgrade = true },
}

local function compose(state, height, upgrade)
  if not upgrade then
    icon("hud_software", "hud/software", 3, height - 70, 53, "software", "toolbar.software")
  end
  local y = height - 42
  for i, pane in ipairs(panes) do
    if (pane.upgrade or false) == upgrade then
      local id = pane.id or pane.name
      local offset = i - 1
      icon("hud_" .. id, "hud/" .. (pane.image or id), 60 + 27 * offset, y, 24,
        pane.name, "toolbar." .. pane.name)
      if not upgrade then host.image_label(key .. pane.name .. ".label") end
      host.toggle_when(pane.name)
      host.slide(60, y, 200 + 100 * offset)
    end
  end
  return "form"
end

local function handle(state, action, upgraded, selected)
  if action == "software" then
    host.command("navigate", action)
    return state
  end
  for _, pane in ipairs(panes) do
    if pane.name == action and (not pane.upgrade or upgraded) then
      host.command("navigate", selected == action and "none" or action)
      return state
    end
  end
  return ""
end

return { open = function() return "toolbar" end, compose = compose, handle = handle }
