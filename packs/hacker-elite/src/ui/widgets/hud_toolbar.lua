-- SPDX-License-Identifier: GPL-3.0-or-later
local icon = (...).hud_icon.draw
local key = "hacker-elite:hud.toolbar."
local toolbar = (...).toolbar_panes

local function compose(state, height, part)
  if part == "lan-view" then
    host.text("hud_lanview", "hacker-elite:public-service.lan-router.view.toggle", "button",
      222, height - 42, 32, 24, "lan-view", "")
    return "form"
  end
  local upgrade = part == "connection-analysis"
  if part ~= "base" and not upgrade then return "" end
  if not upgrade then
    icon("hud_software", "hud/software", 3, height - 70, 53, "software", "toolbar.software")
    host.bind_form(toolbar.launcher)
  end
  local y = height - 42
  for i, pane in ipairs(toolbar.panes) do
    if (pane.upgrade or false) == upgrade then
      local id = pane.id or pane.name
      local offset = i - 1
      icon("hud_" .. id, "hud/" .. (pane.image or id), 60 + 27 * offset, y, 24,
        pane.name, "toolbar." .. pane.name)
      if not upgrade then host.image_label(key .. pane.name .. ".label") end
      host.toggle_when(pane.destination)
      host.slide(60, y, 200 + 100 * offset)
    end
  end
  return "form"
end

local function handle(state, action, upgraded, selected, lan_view)
  if action == "lan-view" then
    if not lan_view then return "" end
    host.command("toggle-lan", "")
    return state
  end
  if action == "software" then
    host.command("navigate", toolbar.launcher)
    return state
  end
  local pane = toolbar.find(action)
  if not pane or (pane.upgrade and not upgraded) then return "" end
  local destination = pane.destination
  host.command("navigate", selected == destination and "none" or destination)
  return state
end

return { open = function() return "toolbar" end, compose = compose, handle = handle }
