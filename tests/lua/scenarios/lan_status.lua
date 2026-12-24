-- SPDX-License-Identifier: GPL-3.0-or-later
local title, body = "messagescreen_subtitle", "messagescreen_message"
local fax = "Network fax and print service."
local staged = "0,1,2,3,4,5"

local function guest()
  assert(host.same_connection() and host.same_logs())
  assert(not host.password() and not host.identity())
  assert(not host.permits("files.list") and not host.permits("logs.read"))
  assert(host.pursuit() == "dormant")
end

local function enter(node, subtitle, message)
  host.select_node(node)
  host.click("lan_connect")
  assert(host.lan_node() == node and host.caption(title) == subtitle)
  assert(host.caption(body) == "")
  host.advance(1000)
  local shown = host.caption(body)
  assert(#shown > 0 and #shown < #message and string.sub(message, 1, #shown) == shown)
  host.advance(1000)
  assert(host.caption(body) == message, host.caption(body))
  guest()
end

local function retained(node)
  assert(host.lan_node() == node and host.lan_path() == staged and host.same_connection())
  assert(host.caption(title) == "Fax Printer" and host.caption(body) == fax)
end

local function inspect_partial()
  host.select_node(6)
  assert(host.caption("lan_node_preview") == "Hub")
  retained(4)
end

local function file_server()
  host.click("hud_lanview")
  assert(host.caption("lansystem 5") == "File Server")
  host.select_node(5)
  retained(4)
  inspect_partial()
  host.click("lan_title")
  assert(host.bounds("lan_title", "w") == 0 and host.bounds(title, "w") > 0)
  retained(4)
  host.click("hud_lanview")
  assert(host.bounds("lan_title", "w") > 0 and host.caption("lan_node_preview") == "Fax Printer")
  retained(4)
  inspect_partial()
  host.select_node(5)
  host.click("lan_connect")
  retained(5)
  assert(host.bounds("lan_title", "w") > 0)
  guest()
  host.world_tick()
  assert(host.pursuit() == "alert" and host.same_logs())
  assert(host.bounds("lan_title", "w") > 0 and host.caption("lan_pursuit_status") == "Administrator on alert")
  host.click("lan_title")
  assert(host.bounds("lan_title", "w") == 0)
  retained(5)
end

local function run(restore)
  host.click("hud_lanview")
  host.select_node(1)
  enter(2, "Session Key Server", "Session key service.")
  host.click("hud_lanview")
  local shift = restore and "Revised shift note: Réseau review at 10:30." or "Shift note: Réseau review at 09:20."
  enter(3, "Fax Printer", fax .. "\n\n" .. shift .. "\n\nCheck the dispatch register.")
  host.click("hud_lanview")
  enter(4, "Fax Printer", fax)
  file_server()
  return nil
end

return {run = run}
