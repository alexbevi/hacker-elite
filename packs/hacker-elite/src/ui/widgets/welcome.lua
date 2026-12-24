-- SPDX-License-Identifier: GPL-3.0-or-later
local function draw(address, message, button)
  local prefix = message.prefix or "messagescreen_"
  host.text(prefix .. "maintitle", message.title, "title", 80, 60, 350, 25, "", "")
  host.text(prefix .. "subtitle", message.subtitle, "subtitle", 80, 80, 350, 20, "", "")
  host.text(prefix .. "message", message.body, "body", 50, 120, 400, 245, "", "")
  host.reveal(2000)
  if not button then return end

  local x = button.x or 320 - button.width // 2
  local id = button.id or "messagescreen_click 1 " .. address
  host.text(id, button.label, button.style or "button", x, button.y or 370, button.width, button.height or 20,
            button.action, button.tooltip or button.label)
end

return { draw = draw }
