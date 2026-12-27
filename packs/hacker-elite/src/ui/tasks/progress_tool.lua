-- SPDX-License-Identifier: GPL-3.0-or-later

local tools = {
  Proxy_Disable = {catalog = "proxy-disable", controls = "proxydisable"},
  Firewall_Disable = {catalog = "firewall-disable", controls = "firewalldisable"},
  LAN_Scan = {catalog = "lan-scan", controls = "lanscan", lan = true},
  LAN_Probe = {catalog = "lan-probe", controls = "lanprobe", lan = true, node = true},
  LAN_Spoof = {catalog = "lan-spoof", controls = "lanspoof", lan = true, node = true},
  LAN_Force = {catalog = "lan-force", controls = "lanforce", lan = true, node = true},
}

local lan_phases = {"scanning", "links", "finished", "failed", "unavailable"}

local function compose(_, instance, title)
  local tool = assert(tools[title], "Unknown progress tool")
  local key = "hacker-elite:" .. tool.catalog .. ".ui."
  local function control(role, x, y, w, h, action, tooltip)
    host.control(role, tool.controls .. "_" .. role .. " " .. instance,
      x, y, w, h, action or "", tooltip and key .. tooltip or "")
  end

  local y = tool.node and 450 or 422
  control("title", 265, y, 20, 15, not tool.node and "primary", "go.tooltip")
  control("border", 285, y, 120, 15, tool.node and "primary")
  control("progress", 285, y + 1, 0, 13, tool.node and "primary", "progress.tooltip")
  control("close", 405, y + 1, 13, 13, "close", "close.tooltip")
  host.icon(tool.node and "software/lan.tif" or "software/go.tif")
  host.close_images("close.tif", "close_h.tif", "close_c.tif")
  host.border("normal", 0.2, 0.2, 0.4, 0.3, 0.3, 0.5)
  host.border("hover", 0.2, 0.2, 0.5, 0.5, 0.5, 0.6)
  host.border("pressed", 0.5, 0.5, 0.6, 0.7, 0.7, 0.6)

  host.caption("title", key .. "title", 0)
  if tool.lan then
    for _, phase in ipairs(lan_phases) do
      host.caption(phase, key .. "status." .. phase, 0)
    end
  else
    host.caption("success", key .. "status.success", 50)
    host.caption("failed", key .. "status.failed", 50)
  end
  return "window"
end

return {
  open = function() return "progress" end,
  compose = compose,
  handle = function(state) return state end,
}
