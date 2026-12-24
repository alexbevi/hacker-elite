-- SPDX-License-Identifier: GPL-3.0-or-later
local terminal = (...).terminal
local victory = "hacker-elite:plot.revelation-victory.ending"
local defeat = "hacker-elite:plot.revelation-deadline.arc-defeat"
local delay, clock_unit = 5000, 1000

local lost = { id = "connection_lost", style = "center", x = 220, y = 230, width = 450, height = 200 }
local function body(x, y, width, height)
  return { id = "disavowed", style = "clipped-body", x = x, y = y, width = width, height = height }
end
local ordinary = body(120, 130, 450, 200)
local grand_tour = body(180, 130, 450, 350)
local authored = body(248, 210, 528, 300)

local function narrative(producer, key, released)
  if not producer then return lost, "hacker-elite:connection-lost.body" end
  if producer ~= "hacker-elite:world.plot-scene" then
    return ordinary, "hacker-elite:disavowed.body", true
  end
  -- The release flag can precede the scene that settles GrandTour.
  if key == defeat and released then return grand_tour, victory end
  local reason = host.cell(0, "reason")
  if key == victory then return grand_tour, reason end
  if key == defeat then return ordinary, reason end
  return authored, reason
end

local function compose(_, _, _, _, _, _, producer, key, released)
  local panel, text, logo = narrative(producer, key, released)
  if logo then terminal.logo() end
  host.text(panel.id, text, panel.style, panel.x, panel.y, panel.width, panel.height, "inspect", "")
  host.hover_border()
  host.reveal_after(delay, clock_unit, host.bytes(text) * 50)
  terminal.return_button(panel.id .. "_mainmenu")
  host.show_after(delay, clock_unit)
  return "form"
end

local function open()
  return "waiting"
end

local function handle(state, action)
  if action ~= "return" then return "" end
  host.command("open", "login")
  return state
end

return { open = open, compose = compose, handle = handle }
