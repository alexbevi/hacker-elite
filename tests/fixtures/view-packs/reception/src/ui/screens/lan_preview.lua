-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router.view."

local function compose(state, address, initial, count, selected, changed, bridge)
  assert((count == 2 or count == 3) and not bridge)
  local width, height = 89, 31
  host.region("overview", 58, 75, 425, 386, "", "")
  host.region("full", 58, 75, 425, 420, "", "")
  host.region("fitted", 71, 127, 392, 242, "", "")
  host.region("viewport", 72, 129, 399, 243, "", "")
  host.text("alert", prefix .. "pursuit-alert", "center", 72, 110, 399, 18, "", "")
  host.text("following", prefix .. "receiver", "center", 72, 110, 399, 18, "", "")
  host.text("caught", prefix .. "pursuit-caught", "center", 72, 110, 399, 18, "", "")
  host.text("unknown", prefix .. "unknown", "center", 0, 0, width, height, "", "")
  for i = 1, count do
    local kind = host.value(i, "kind", 0)
    assert(host.number(i, "subnet") == 0)
    host.text("node " .. i, prefix .. "terminal", "center", 0, 0, width, height, "", "")
    host.text("heading " .. i, prefix .. "receiver", "center", 64, 370, 393, 19, "", "")
    host.text("detail " .. i, prefix .. "detail." .. kind, "clipped-body", 64, 389, 393, 30, "", "")
    host.reveal(1000)
  end
  local function button(id, key, x, y, action)
    host.text("lan_" .. id, prefix .. key, "center", x, y, 90, 26, action or key, "")
  end
  button("title", "title", 68, 81, "close")
  button("scale", "full-size", 330, 81)
  button("fit", "fit-map", 342, 81)
  button("back", "reset", 57, 422, "restart")
  button("cancel", "back", 188, 422)
  button("connect", "connect", 319, 422)
  for i, direction in ipairs({"left", "right", "up", "down"}) do
    button("pan_" .. direction, "pan-" .. direction, 64 + (i - 1) * 100, 457)
  end
  return "form"
end

local function handle(state, action, full_size)
  if action == "restart" then
    host.command("reset", "")
  elseif full_size and action == "pan-left" then
    host.command("pan-x", "-25")
  elseif full_size and action == "pan-right" then
    host.command("pan-x", "25")
  elseif string.sub(action, 1, 4) ~= "pan-" then
    host.command(action, "")
  end
  return state
end

return {open = function() return "preview" end, handle = handle, compose = compose}
