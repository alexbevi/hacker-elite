-- SPDX-License-Identifier: GPL-3.0-or-later

local products = {[1] = "proxy", [2] = "firewall", [4] = "monitor"}
local tip = "hacker-elite:desktop.security-bypass."

local function image(id, normal, hover, pressed, x, y, w, h, action)
  host.image(id, normal, hover or normal, pressed or normal, x, y, w, h, -1, action or "", "")
  host.blend_image()
  host.fit_image()
end

local function compose(_, instance, kind)
  local name = assert(products[kind])
  host.program_name("hacker-elite:software.market.product." .. name .. "-bypass.name")
  local suffix = " " .. instance
  local x, y = 100, 100

  image("sbypass_main" .. suffix, "software/proxybypass.tif", nil, nil, x, y, 32, 32, "select")
  host.tooltip(tip .. "select")
  image("sbypass_pause" .. suffix, "software/pause.tif", "software/pause_h.tif", "software/pause_c.tif",
    x + 1, y + 1, 12, 12, "pause")
  host.tooltip(tip .. "pause")
  image("sbypass_close" .. suffix, "close.tif", "close_h.tif", "close_c.tif", x + 19, y + 1, 12, 12, "close")
  host.tooltip(tip .. "close")
  image("sbypass_title" .. suffix, "software/proxy.tif", nil, nil, x + 1, y + 19, 12, 12)
  image("sbypass_status" .. suffix, "software/greenlight.tif", nil, "software/redlight.tif",
    x + 19, y + 19, 12, 12)
  host.image_switch()
  return "window"
end

return {
  open = function() return "bypass" end,
  compose = compose,
  handle = function(state) return state end,
}
