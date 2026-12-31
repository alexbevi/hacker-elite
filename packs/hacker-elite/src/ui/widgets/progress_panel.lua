-- SPDX-License-Identifier: GPL-3.0-or-later

local function controls(prefix, instance)
  return function(role, x, y, w, h, action, tooltip, id)
    host.control(role, prefix .. "_" .. (id or role) .. " " .. instance,
      x, y, w, h, action or "", tooltip or "")
  end
end

local function art(icon)
  host.icon(icon)
  host.close_images("close.tif", "close_h.tif", "close_c.tif")
  host.border("normal", 0.2, 0.2, 0.4, 0.3, 0.3, 0.5)
  host.border("hover", 0.2, 0.2, 0.5, 0.5, 0.5, 0.6)
  host.border("pressed", 0.5, 0.5, 0.6, 0.7, 0.7, 0.6)
end

return {controls = controls, art = art}
