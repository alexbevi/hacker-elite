-- SPDX-License-Identifier: GPL-3.0-or-later

local function panel(buttons)
  local index = {}
  for i, button in ipairs(buttons) do
    assert(not index[button.id])
    index[button.id] = i
  end

  local function next_focus(focus, enabled)
    local start = index[focus] or 0
    for offset = 1, #buttons do
      local button = buttons[(start + offset - 1) % #buttons + 1]
      if enabled(button.id) then return button.id end
    end
    return ""
  end

  local function input(focus, event, key, enabled)
    local activation
    if event == "click" then
      activation = host.hit_region()
    elseif event == "key" then
      if key == "Tab" then return next_focus(focus, enabled) end
      if key == "Return" then activation = focus end
    end
    if activation and index[activation] and enabled(activation) then
      return activation, activation
    end
    return focus
  end

  local function compose(focus, enabled)
    for _, button in ipairs(buttons) do
      local active = enabled(button.id)
      local color = 0x405040
      if active then
        color = focus == button.id and 0xFFBB20 or 0x4B8254
        host.region(button.id, button.x, button.y, button.w, button.h)
      end
      host.rect(button.x, button.y, button.w, button.h, color)
    end
  end

  return {input = input, compose = compose}
end

return {panel = panel}
