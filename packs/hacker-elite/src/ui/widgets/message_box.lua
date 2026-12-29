-- SPDX-License-Identifier: GPL-3.0-or-later
local function action_layout(kind, width, count)
  if kind == "confirmation" then
    return -116, 132, 100
  end
  if kind == "choice" then
    local step = (width - 16) // count
    local button_width = math.min(100, step - 4)
    return -((step * (count - 1) + button_width) // 2), step, button_width
  end
  return -50, 0, 100
end

local function compose(kind, canvas_width, canvas_height, count)
  local width = 200
  if kind == "confirmation" then
    width = 300
  elseif kind == "choice" then
    width = math.min(canvas_width, 360)
  end
  local center, top = canvas_width // 2, canvas_height // 3
  local left = center - width // 2

  host.reveal(50)
  host.region("panel", left, top, width, 140)
  host.region("title", left + 2, top + 2, width - 5, 15)
  host.region("body", left + 2, top + 20, width - 5, 80)
  host.region("text", left + 12, top + 22, width - 25, 76)
  if kind == "error" then
    host.region("reference", left + 2, top + 125, width - 5, 14)
  end

  local start, step, button_width = action_layout(kind, width, count)
  for index = 1, count do
    host.action(index, center + start + (index - 1) * step, top + 110, button_width, 15)
  end
  return "form"
end

return { compose = compose }
